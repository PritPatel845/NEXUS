#include <string.h>
#include <math.h>
#include "robot_state.h"

RobotValidationResult nexus_robot_state_validate(
    const NexusRobotState *state
) {
    // 1. Check pointer
    if (state == NULL) {
        return ROBOT_INVALID_ARGUMENT;
    }

    // 2. Validate robot ID: NX-NNN
    const char *id = state->robot_id;

    if (id[0] != 'N' ||
        id[1] != 'X' ||
        id[2] != '-') {
        return ROBOT_INVALID_ID;
    }

    for (int i = 3; i < 6; i++) {
        if (id[i] < '0' || id[i] > '9') {
            return ROBOT_INVALID_ID;
        }
    }

    if (id[6] != '\0') {
        return ROBOT_INVALID_ID;
    }

    // 3. Validate status
    switch (state->status) {
        case ROBOT_STATUS_IDLE:
        case ROBOT_STATUS_MOVING:
        case ROBOT_STATUS_CHARGING:
        case ROBOT_STATUS_ERROR:
            break;

        default:
            return ROBOT_INVALID_STATUS;
    }

    // 4. Validate coordinates
    if (!isfinite(state->x) || !isfinite(state->y)) {
        return ROBOT_INVALID_POSITION;
    }

    // 5. Validate battery
    if (!isfinite(state->battery) ||
        state->battery < 0.0 ||
        state->battery > 100.0) {
        return ROBOT_INVALID_BATTERY;
    }

    // 6. Validate timestamp
    if (state->timestamp_ms < 0) {
        return ROBOT_INVALID_TIMESTAMP;
    }

    // 7. Validate sequence number
    if (state->sequence_number < 0) {
        return ROBOT_INVALID_SEQUENCE_NUMBER;
    }

    return ROBOT_VALID;
}
