#pragma once
// Parser for .pgdl objects files (see lang_format.pgdl).
//
// Grammar (whitespace/newlines are insignificant, `//` starts a comment):
//
//   file      := node*
//   node      := modifier* ( operation | primitive ) [',' | ';']
//   modifier  := 'smooth' '(' number ')'
//   operation := ('union' | 'intersection' | 'difference') '{' node+ '}'
//   primitive := ('sphere' | 'cube') '[' [ prop ( ';' prop )* [';'] ] ']'
//   prop      := name '(' number ( ',' number )* ')'
//
// Properties may appear in any order and all are optional:
//   pos / position (x,y,z)      default 0,0,0
//   rotation / rot (x,y,z)      euler angles in DEGREES, default 0,0,0
//   size / dim     (a,b,c)      cube only, default 1,1,1
//   rad / radius   (r)          sphere only, default 1
// A vec3 property given a single value is broadcast: size(2) == size(2,2,2).
//
// Output is a flat Object array in postfix (RPN) order, which is how
// raymarching.comp evaluates it: primitives push a distance, operations pop
// two. An operation with N children is emitted as a left fold:
//   union{A B C}  ->  A B UNION C UNION
// Several top-level nodes are joined the same way with a plain union (k = 0).
//
// Object field mapping:
//   xyzr.xyz = pos,  xyzr.w = radius (sphere)
//   qrot     = rotation quaternion (cglm versor: x, y, z, w)
//   dimk.xyz = size (cube)
//   k        = smooth(k) of an operation (0 when not smooth)
//   type     = enum operationTypes

#include "structs.h"
#include <cglm/cglm.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 1024
void getLine(FILE *pfile, char *line) {
    fgets(line, MAX_LINE_LENGTH, pfile);
}

#define PARSE_MAX_IDENT 32
#define PARSE_MAX_ARGS 4

typedef struct {
  const char *src;
  const char *cur;
  int line;
  bool failed;

  Object *objects;
  uint32_t count;
  uint32_t capacity;
} Parser;

static void parseError(Parser *p, const char *msg, const char *detail) {
  if (p->failed)
    return; // only report the first error
  p->failed = true;
  fprintf(stderr, "Parse error (line %d): %s%s%s\n", p->line, msg,
          detail ? " " : "", detail ? detail : "");
}

// Skips whitespace and `//` comments, keeping the line counter up to date.
static void skipSpace(Parser *p) {
  for (;;) {
    while (isspace((unsigned char)*p->cur)) {
      if (*p->cur == '\n')
        p->line++;
      p->cur++;
    }
    if (p->cur[0] == '/' && p->cur[1] == '/') {
      while (*p->cur && *p->cur != '\n')
        p->cur++;
      continue;
    }
    return;
  }
}

// Consumes `c` if it is the next non-space character.
static bool accept(Parser *p, char c) {
  skipSpace(p);
  if (*p->cur == c) {
    p->cur++;
    return true;
  }
  return false;
}

static void expect(Parser *p, char c) {
  if (!accept(p, c)) {
    char detail[32];
    snprintf(detail, sizeof detail, "'%c'", c);
    parseError(p, "expected", detail);
  }
}

static bool peek(Parser *p, char c) {
  skipSpace(p);
  return *p->cur == c;
}

// Reads an identifier (letters, digits, '_') into `out`, lowercased.
static bool readIdent(Parser *p, char out[PARSE_MAX_IDENT]) {
  skipSpace(p);
  size_t n = 0;
  if (!isalpha((unsigned char)*p->cur) && *p->cur != '_')
    return false;
  while (isalnum((unsigned char)*p->cur) || *p->cur == '_') {
    if (n + 1 < PARSE_MAX_IDENT)
      out[n++] = (char)tolower((unsigned char)*p->cur);
    p->cur++;
  }
  out[n] = '\0';
  return true;
}

static float readNumber(Parser *p) {
  skipSpace(p);
  char *end;
  float value = strtof(p->cur, &end);
  if (end == p->cur) {
    parseError(p, "expected a number", NULL);
    return 0.0f;
  }
  p->cur = end;
  return value;
}

// Reads `( n, n, ... )` and returns how many numbers were read.
static int readArgs(Parser *p, float args[PARSE_MAX_ARGS]) {
  int n = 0;
  expect(p, '(');
  if (p->failed)
    return 0;
  if (accept(p, ')'))
    return 0;
  do {
    float v = readNumber(p);
    if (p->failed)
      return 0;
    if (n < PARSE_MAX_ARGS)
      args[n] = v;
    n++;
  } while (accept(p, ','));
  expect(p, ')');
  return n;
}

// Reads a vec3 argument list; a single value is broadcast to all components.
static void readVec3(Parser *p, const char *name, float *out) {
  float args[PARSE_MAX_ARGS];
  int n = readArgs(p, args);
  if (p->failed)
    return;
  if (n == 1) {
    out[0] = out[1] = out[2] = args[0];
  } else if (n == 3) {
    out[0] = args[0];
    out[1] = args[1];
    out[2] = args[2];
  } else {
    parseError(p, "expected 1 or 3 values for", name);
  }
}

static float readScalar(Parser *p, const char *name) {
  float args[PARSE_MAX_ARGS];
  int n = readArgs(p, args);
  if (!p->failed && n != 1)
    parseError(p, "expected 1 value for", name);
  return n >= 1 ? args[0] : 0.0f;
}

static void emit(Parser *p, const Object *object) {
  if (p->count == p->capacity) {
    uint32_t capacity = p->capacity ? p->capacity * 2 : 16;
    Object *grown = realloc(p->objects, capacity * sizeof(Object));
    if (!grown) {
      parseError(p, "out of memory", NULL);
      return;
    }
    p->objects = grown;
    p->capacity = capacity;
  }
  p->objects[p->count++] = *object;
}

static void emitOperation(Parser *p, uint32_t type, float k) {
  Object op = {.type = type, .k = k};
  glm_quat_identity(op.qrot);
  emit(p, &op);
}

static void parsePrimitive(Parser *p, uint32_t type) {
  Object obj = {.type = type};
  float rotation[3] = {0.0f, 0.0f, 0.0f};
  glm_vec3_fill(obj.dimk, 1.0f);
  obj.xyzr[3] = 1.0f;

  expect(p, '[');
  while (!p->failed && !peek(p, ']')) {
    char name[PARSE_MAX_IDENT];
    if (!readIdent(p, name)) {
      parseError(p, "expected a property name", NULL);
      break;
    }

    if (!strcmp(name, "pos") || !strcmp(name, "position")) {
      readVec3(p, name, obj.xyzr);
    } else if (!strcmp(name, "rotation") || !strcmp(name, "rot")) {
      readVec3(p, name, rotation);
    } else if (type == CUBE &&
               (!strcmp(name, "size") || !strcmp(name, "dim"))) {
      readVec3(p, name, obj.dimk);
    } else if (type == SPHERE &&
               (!strcmp(name, "rad") || !strcmp(name, "radius"))) {
      obj.xyzr[3] = readScalar(p, name);
    } else {
      parseError(p, "unknown property", name);
      break;
    }

    // Properties are separated by ';' (or ','); a trailing one is allowed.
    if (!accept(p, ';'))
      accept(p, ',');
  }
  expect(p, ']');

  glm_vec3_scale(rotation, GLM_PIf / 180.0f, rotation); // degrees -> radians
  glm_euler_xyz_quat(rotation, obj.qrot);
  emit(p, &obj);
}

static bool parseNode(Parser *p);

static void parseOperation(Parser *p, uint32_t type, float k) {
  expect(p, '{');
  uint32_t children = 0;
  while (!p->failed && !peek(p, '}')) {
    if (*p->cur == '\0') {
      parseError(p, "missing '}'", NULL);
      return;
    }
    if (!parseNode(p))
      return;
    // Left fold: after the 2nd, 3rd, ... child combine with what's on the stack
    if (++children >= 2)
      emitOperation(p, type, k);
  }
  expect(p, '}');
  if (!p->failed && children < 2)
    parseError(p, "an operation needs at least 2 children", NULL);
}

// Parses one node. Returns false (and sets p->failed) on error.
static bool parseNode(Parser *p) {
  float k = 0.0f;
  bool smooth = false;
  char name[PARSE_MAX_IDENT];

  if (!readIdent(p, name)) {
    parseError(p, "expected a shape or operation", NULL);
    return false;
  }
  while (!strcmp(name, "smooth")) {
    k = readScalar(p, name);
    smooth = true;
    if (p->failed)
      return false;
    if (!readIdent(p, name)) {
      parseError(p, "expected an operation after smooth(k)", NULL);
      return false;
    }
  }

  if (!strcmp(name, "union"))
    parseOperation(p, UNION, k);
  else if (!strcmp(name, "intersection") || !strcmp(name, "intersect"))
    parseOperation(p, INTERSECTION, k);
  else if (!strcmp(name, "difference") || !strcmp(name, "subtract"))
    parseOperation(p, DIFFERENCE, k);
  else if (!strcmp(name, "sphere") && !smooth)
    parsePrimitive(p, SPHERE);
  else if (!strcmp(name, "cube") && !smooth)
    parsePrimitive(p, CUBE);
  else if (!strcmp(name, "sphere") || !strcmp(name, "cube"))
    parseError(p, "smooth(k) can only be applied to an operation:", name);
  else
    parseError(p, "unknown shape or operation", name);

  // Optional separator between sibling nodes
  if (!p->failed && !accept(p, ','))
    accept(p, ';');
  return !p->failed;
}

// Parses source text into a malloc'd Object array (caller frees).
// Returns false and prints the first error on failure; *outObjects is then
// NULL and *outCount is 0.
bool parseObjects(const char *source, Object **outObjects, uint32_t *outCount) {
  Parser p = {.src = source, .cur = source, .line = 1};
  uint32_t roots = 0;

  skipSpace(&p);
  while (!p.failed && *p.cur != '\0') {
    if (!parseNode(&p))
      break;
    if (++roots >= 2)
      emitOperation(&p, UNION, 0.0f); // join top-level nodes with a union
    skipSpace(&p);
  }
  if (!p.failed && roots == 0)
    parseError(&p, "file contains no objects", NULL);

  if (p.failed) {
    free(p.objects);
    *outObjects = NULL;
    *outCount = 0;
    return false;
  }
  *outObjects = p.objects;
  *outCount = p.count;
  return true;
}

// Reads and parses a .pgdl file. See parseObjects.
bool parseObjectsFile(const char *path, Object **outObjects,
                    uint32_t *outCount) {
  *outObjects = NULL;
  *outCount = 0;

  FILE *file = fopen(path, "rb");
  if (!file) {
    fprintf(stderr, "Couldn't open objects file %s\n", path);
    return false;
  }
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);

  char *source = size >= 0 ? malloc((size_t)size + 1) : NULL;
  if (!source) {
    fclose(file);
    fprintf(stderr, "Couldn't read objects file %s\n", path);
    return false;
  }
  size_t read = fread(source, 1, (size_t)size, file);
  source[read] = '\0';
  fclose(file);

  bool ok = parseObjects(source, outObjects, outCount);
  free(source);
  return ok;
}

// Parses `path` into state->data.objects / objBuffer.objectCount, which is
// what createObjectBuffer uploads. Call before createRenderer.
bool loadObjects(State *state, const char *path) {
  Object *objects;
  uint32_t count;
  if (!parseObjectsFile(path, &objects, &count))
    return false;
  free(state->data.objects);
  state->data.objects = objects;
  state->data.objBuffer.objectCount = count;
  return true;
}
