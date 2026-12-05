#pragma once

#include "structs.h"
#include "utils.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
// circular buffer do rrayi do comupte shadera

// Parsuje liczby z nawiasu, np. "sphere(1.0f, 1.0f, 3.0f, 1.55f)".
// Zapisuje do maxCount wartości w out, zwraca ile faktycznie odczytano.
int extractFloats(const char *codeLine, float *out, int maxCount) {
  const char *p = strchr(codeLine, '(');
  if (p == NULL)
    return 0;
  p++;

  int count = 0;
  while (count < maxCount) {
    char *end;
    float value = strtof(p, &end); // sam pomija wiodące spacje
    if (end == p)
      break; // brak liczby (np. pusty nawias albo śmieci)
    out[count++] = value;
    p = end;

    if (*p == 'f' || *p == 'F') // sufiks literału C: 1.55f
      p++;
    while (isspace((unsigned char)*p))
      p++;

    if (*p == ',') {
      p++;
      continue;
    }
    break; // ')' albo koniec linii
  }
  return count;
}

bool extractVec4(const char *codeLine, vec4 out) {
  return extractFloats(codeLine, out, 4) == 4;
}

int getStringIndex(const char *codeLine, const char **strings, size_t count) {
  while (isspace((unsigned char)*codeLine))
    codeLine++;

  size_t nameLength = 0;
  while (isalnum((unsigned char)codeLine[nameLength]) ||
         codeLine[nameLength] == '_')
    nameLength++;

  if (nameLength == 0)
    return -1;

  for (size_t i = 0; i < count; i++) {
    if (strlen(strings[i]) == nameLength &&
        strncmp(codeLine, strings[i], nameLength) == 0)
      return (int)i;
  }
  return -1;
}

static bool expectChar(const char **p, char c) {
  while (isspace((unsigned char)**p))
    (*p)++;
  if (**p != c)
    return false;
  (*p)++;
  return true;
}

// Czyta liczbę całkowitą >= 0 (indeks SDF-a).
static bool parseIndex(const char **p, int *out) {
  char *end;
  long value = strtol(*p, &end, 10); // sam pomija wiodące spacje
  if (end == *p || value < 0)
    return false;
  *out = (int)value;
  *p = end;
  return true;
}

// Czyta float z opcjonalnym sufiksem 'f' (np. 0.5f).
static bool parseFloat(const char **p, float *out) {
  char *end;
  float value = strtof(*p, &end);
  if (end == *p)
    return false;
  if (*end == 'f' || *end == 'F')
    end++;
  *out = value;
  *p = end;
  return true;
}

// "union(0, 1)"        (hasK = false) -> arg1 = 0, arg2 = 1, k = 1
// "sunion(0, 1, 0.5f)" (hasK = true)  -> arg1 = 0, arg2 = 1, k = 0.5
// Zwraca false przy złej składni, np. "union(1.5, 2)" albo brak k.
bool extractOperationArgs(const char *codeLine, BooleanOperation *operation,
                          bool hasK) {
  const char *p = strchr(codeLine, '(');
  if (p == NULL)
    return false;
  p++;

  if (!parseIndex(&p, &operation->arg1) || !expectChar(&p, ',') ||
      !parseIndex(&p, &operation->arg2))
    return false;

  operation->k = 1.0f; // domyślne k dla operacji nie-smooth
  if (hasK && (!expectChar(&p, ',') || !parseFloat(&p, &operation->k)))
    return false;

  return expectChar(&p, ')');
}

// Zwraca false, jeśli linia nie jest poprawną operacją.
bool extratractOperation(const char *codeLine, BooleanOperation *operation) {
  static const char *operationTypes[] = {
      "union", "sunion", "intersection", "sintersection", "difference",
  };
  static const int typeOf[] = {
      OPERATION_TYPE_UNION,        OPERATION_TYPE_UNION,
      OPERATION_TYPE_INTERSECTION, OPERATION_TYPE_INTERSECTION,
      OPERATION_TYPE_DIFFERENCE,
  };

  int operationIndex =
      getStringIndex(codeLine, operationTypes, ARRAY_COUNT(operationTypes));
  if (operationIndex < 0)
    return false;

  operation->operationType = typeOf[operationIndex];

  if (operationIndex == 0 || operationIndex == 2 || operationIndex == 4) {
    return extractOperationArgs(codeLine, operation, false); // bez k
  }
  return extractOperationArgs(codeLine, operation, true); // smooth, z k
}
void translate(const char *codeLine, BooleanOperation *operations,
               uint32_t *operationIndex, Sphere *spheres,
               uint32_t sphereIndex) {

  static const char *dataTypes[] = {
      "sphere",
      "cube",
  };
}