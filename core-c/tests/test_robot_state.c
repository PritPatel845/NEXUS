
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "robot_state.h"

static NexusRobotState create_valid_state(void) {
    NexusRobotState state = {
        "NX-001",
        ROBOT_STATUS_IDLE,
        10.5,
        20.5,
        85.0,
        1730000000000,
        1
    };

    return state;
}

int main(void) {
    NexusRobotState state = create_valid_state();

    // Valid state
    assert(nexus_robot_state_validate(&state) == ROBOT_VALID);

    // Invalid robot ID
    state = create_valid_state();
    state.robot_id[0] = 'A';
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_ID);

    // Invalid status
    state = create_valid_state();
    state.status = (RobotStatus)99;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_STATUS);

    // Invalid position
    state = create_valid_state();
    state.x = INFINITY;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_POSITION);

    // Invalid battery
    state = create_valid_state();
    state.battery = -1.0;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_BATTERY);

    state = create_valid_state();
    state.battery = 101.0;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_BATTERY);

    // Negative timestamp
    state = create_valid_state();
    state.timestamp_ms = -1;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_TIMESTAMP);

    // Negative sequence number
    state = create_valid_state();
    state.sequence_number = -1;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_SEQUENCE_NUMBER);

    // Null pointer
    assert(nexus_robot_state_validate(NULL) == ROBOT_INVALID_ARGUMENT);



    // Battery boundary values
    state = create_valid_state();
    state.battery = 0.0;
    assert(nexus_robot_state_validate(&state) == ROBOT_VALID);

    state = create_valid_state();
    state.battery = 100.0;
    assert(nexus_robot_state_validate(&state) == ROBOT_VALID);

    // Negative coordinates are valid
    state = create_valid_state();
    state.x = -50.0;
    state.y = -20.0;
    assert(nexus_robot_state_validate(&state) == ROBOT_VALID);

    // NaN position is invalid
    state = create_valid_state();
    state.x = NAN;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_POSITION);

    // Infinite battery is invalid
    state = create_valid_state();
    state.battery = INFINITY;
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_BATTERY);

    // Invalid robot ID format
    state = create_valid_state();
    state.robot_id[3] = 'A';
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_ID);

    // Invalid robot ID length / termination
    state = create_valid_state();
    state.robot_id[6] = 'X';
    assert(nexus_robot_state_validate(&state) == ROBOT_INVALID_ID);

    // Zero timestamp and sequence are valid
    state = create_valid_state();
    state.timestamp_ms = 0;
    state.sequence_number = 0;
    assert(nexus_robot_state_validate(&state) == ROBOT_VALID);


    printf("All robot state tests passed!\n");
    return 0;

    
}
