
#ifndef NEXUS_ROBOT_STATE_H
#define NEXUS_ROBOT_STATE_H

#include <stdint.h>

typedef enum {
    ROBOT_STATUS_IDLE,
    ROBOT_STATUS_MOVING,
    ROBOT_STATUS_CHARGING,
    ROBOT_STATUS_ERROR
} RobotStatus;

typedef struct {
    char robot_id[7];
    RobotStatus status;
    double x;
    double y;
    double battery;
    int64_t timestamp_ms;
    int64_t sequence_number;
} NexusRobotState;

typedef enum {
    ROBOT_VALID,
    ROBOT_INVALID_ARGUMENT,
    ROBOT_INVALID_ID,
    ROBOT_INVALID_STATUS,
    ROBOT_INVALID_POSITION,
    ROBOT_INVALID_BATTERY,
    ROBOT_INVALID_TIMESTAMP,
    ROBOT_INVALID_SEQUENCE_NUMBER
} RobotValidationResult;
RobotValidationResult nexus_robot_state_validate(
    const NexusRobotState *state
);
#endif
