#pragma once
#include "structs.h"
#include "utils.h"

void writeInterpretedBuffers(State *state) {
    static Sphere spheres[] = {
        {
            .center = {0.0f, 0.0f, 0.0f},
            .radius = 1.0f
        },
        {
            .center = {-0.7f, 0.0f, -0.7f},
            .radius = 1.0f
        },
        {.center = {0.7f, 0.0f, -0.7f},
        .radius = 1.0f
        },
        {.center = {-0.7f, 0.0f, 0.7f},
        .radius = 1.0f
        },
        {
        .center = {0.7f, 0.0f, 0.7f},
        .radius = 1.0f}
    };
    state->data.spheres = spheres;
    state->data.sphereCount = ARRAY_COUNT(spheres);

    static BooleanOperation operations[] = {
        {
            .operationType = OPERATION_TYPE_DIFFERENCE,
            .arg1 = 0,
            .arg2 = 1,
        },
{
    .operationType = OPERATION_TYPE_DIFFERENCE,
    .arg1 = 0,
    .arg2 = 2,
},
{
    .operationType = OPERATION_TYPE_DIFFERENCE,
    .arg1 = 0,
    .arg2 = 3,
},
{
    .operationType = OPERATION_TYPE_DIFFERENCE,
    .arg1 = 0,
    .arg2 = 4,
}
    };
    state->data.operations = operations;
    state->data.operationCount = ARRAY_COUNT(operations);
}
