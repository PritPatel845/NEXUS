
#include <assert.h>
#include <stdio.h>

#include "sequence_manager.h"

int main(void) {
    RobotSequenceTracker tracker;

    // Valid initialization
    assert(
        sequence_tracker_init(&tracker, "NX-001", 43)
        == SEQUENCE_ACCEPTED
    );

    assert(tracker.last_accepted_sequence == 43);
    assert(tracker.pending_count == 0);

    // Verify robot ID
    assert(tracker.robot_id[0] == 'N');
    assert(tracker.robot_id[1] == 'X');
    assert(tracker.robot_id[2] == '-');
    assert(tracker.robot_id[3] == '0');
    assert(tracker.robot_id[4] == '0');
    assert(tracker.robot_id[5] == '1');

    // Invalid robot ID
    assert(
        sequence_tracker_init(&tracker, "AB-001", 43)
        == SEQUENCE_INVALID_ARGUMENT
    );

    // Negative initial sequence
    assert(
        sequence_tracker_init(&tracker, "NX-001", -1)
        == SEQUENCE_INVALID_ARGUMENT
    );

    // Null tracker
    assert(
        sequence_tracker_init(NULL, "NX-001", 43)
        == SEQUENCE_INVALID_ARGUMENT
    );

    // Null robot ID
    assert(
        sequence_tracker_init(&tracker, NULL, 43)
        == SEQUENCE_INVALID_ARGUMENT
    );  

    NexusRobotState accepted[33];
    size_t accepted_count = 0;

    // Initialize tracker at sequence 43
    assert(
        sequence_tracker_init(&tracker, "NX-001", 43)
        == SEQUENCE_ACCEPTED
    );

    // Create update 45
    NexusRobotState update45 = {
        "NX-001", ROBOT_STATUS_MOVING,
        10.0, 20.0, 80.0, 1730000000000, 45
    };

    // Out-of-order update must be buffered
    assert(
        sequence_tracker_process(
            &tracker, &update45, accepted, 33, &accepted_count
        ) == SEQUENCE_BUFFERED
    );

    assert(tracker.pending_count == 1);
    assert(accepted_count == 0);

    // Create update 46
    NexusRobotState update46 = {
        "NX-001", ROBOT_STATUS_MOVING,
        11.0, 21.0, 79.0, 1730000001000, 46
    };

    assert(
        sequence_tracker_process(
            &tracker, &update46, accepted, 33, &accepted_count
        ) == SEQUENCE_BUFFERED
    );

    assert(tracker.pending_count == 2);

    // Create missing update 44
    NexusRobotState update44 = {
        "NX-001", ROBOT_STATUS_MOVING,
        9.0, 19.0, 81.0, 1730000000500, 44
    };

    // Receiving 44 should release 44, 45 and 46
    assert(
        sequence_tracker_process(
            &tracker, &update44, accepted, 33, &accepted_count
        ) == SEQUENCE_ACCEPTED
    );

    assert(accepted_count == 3);
    assert(accepted[0].sequence_number == 44);
    assert(accepted[1].sequence_number == 45);
    assert(accepted[2].sequence_number == 46);

    assert(tracker.last_accepted_sequence == 46);
    assert(tracker.pending_count == 0);

    // Duplicate update
    assert(
        sequence_tracker_process(
            &tracker, &update46, accepted, 33, &accepted_count
        ) == SEQUENCE_DUPLICATE
    );

    // Stale update
    assert(
        sequence_tracker_process(
            &tracker, &update44, accepted, 33, &accepted_count
        ) == SEQUENCE_STALE
    );

    // Different robot
    NexusRobotState wrong_robot = {
        "NX-002", ROBOT_STATUS_IDLE,
        0.0, 0.0, 100.0, 1730000002000, 47
    };

    assert(
        sequence_tracker_process(
            &tracker, &wrong_robot, accepted, 33, &accepted_count
        ) == SEQUENCE_ROBOT_MISMATCH
    );
// Test insufficient output capacity
assert(sequence_tracker_init(&tracker, "NX-001", 43) == SEQUENCE_ACCEPTED);

// Buffer updates 45 and 46
assert(sequence_tracker_process(
    &tracker, &update45, accepted, 33, &accepted_count
) == SEQUENCE_BUFFERED);

assert(sequence_tracker_process(
    &tracker, &update46, accepted, 33, &accepted_count
) == SEQUENCE_BUFFERED);

// Capacity of 2 is insufficient for updates 44, 45 and 46
assert(sequence_tracker_process(
    &tracker, &update44, accepted, 2, &accepted_count
) == SEQUENCE_INVALID_ARGUMENT);

// Confirm no state was changed
assert(tracker.last_accepted_sequence == 43);
assert(tracker.pending_count == 2);
assert(accepted_count == 0);

// Retry with sufficient capacity
assert(sequence_tracker_process(
    &tracker, &update44, accepted, 3, &accepted_count
) == SEQUENCE_ACCEPTED);

assert(accepted_count == 3);
assert(tracker.last_accepted_sequence == 46);
assert(tracker.pending_count == 0);
     // Test pending buffer capacity
assert(sequence_tracker_init(&tracker, "NX-001", 43) == SEQUENCE_ACCEPTED);

NexusRobotState future_update;

for (int i = 0; i < NEXUS_MAX_PENDING_UPDATES; i++) {
    future_update = (NexusRobotState){
        "NX-001",
        ROBOT_STATUS_MOVING,
        10.0,
        20.0,
        80.0,
        1730000000000 + i,
        45 + i
    };

    assert(sequence_tracker_process(
        &tracker,
        &future_update,
        accepted,
        33,
        &accepted_count
    ) == SEQUENCE_BUFFERED);
}

assert(tracker.pending_count == NEXUS_MAX_PENDING_UPDATES);

// The 33rd pending update must be rejected
future_update.sequence_number = 100;

assert(sequence_tracker_process(
    &tracker,
    &future_update,
    accepted,
    33,
    &accepted_count
) == SEQUENCE_BUFFER_FULL);

assert(tracker.pending_count == NEXUS_MAX_PENDING_UPDATES);
assert(tracker.last_accepted_sequence == 43);
// Test duplicate pending update
assert(sequence_tracker_init(&tracker, "NX-001", 43) == SEQUENCE_ACCEPTED);

assert(sequence_tracker_process(
    &tracker, &update45, accepted, 33, &accepted_count
) == SEQUENCE_BUFFERED);

assert(sequence_tracker_process(
    &tracker, &update45, accepted, 33, &accepted_count
) == SEQUENCE_DUPLICATE);

assert(tracker.pending_count == 1);
assert(tracker.last_accepted_sequence == 43);
    printf("All sequence manager tests passed!\n");

    return 0;
}
