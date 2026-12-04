
#include <string.h>

#include "sequence_manager.h"

SequenceResult sequence_tracker_init(
    RobotSequenceTracker *tracker,
    const char *robot_id,
    int64_t initial_sequence
) {
    if (tracker == NULL || robot_id == NULL) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    if (initial_sequence < 0) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    if (strlen(robot_id) != 6) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    if (robot_id[0] != 'N' ||
        robot_id[1] != 'X' ||
        robot_id[2] != '-') {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    for (int i = 3; i < 6; i++) {
        if (robot_id[i] < '0' || robot_id[i] > '9') {
            return SEQUENCE_INVALID_ARGUMENT;
        }
    }

    memset(tracker, 0, sizeof(*tracker));
    memcpy(tracker->robot_id, robot_id, 7);

    tracker->last_accepted_sequence = initial_sequence;

    return SEQUENCE_ACCEPTED;
}


SequenceResult sequence_tracker_process(
    RobotSequenceTracker *tracker,
    const NexusRobotState *incoming,
    NexusRobotState *accepted_updates,
    size_t accepted_capacity,
    size_t *accepted_count
) {
    if (accepted_count == NULL) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    *accepted_count = 0;

    if (tracker == NULL ||
        incoming == NULL ||
        accepted_updates == NULL ||
        accepted_capacity == 0 ||
        tracker->pending_count > NEXUS_MAX_PENDING_UPDATES) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    if (nexus_robot_state_validate(incoming) != ROBOT_VALID) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    if (strcmp(tracker->robot_id, incoming->robot_id) != 0) {
        return SEQUENCE_ROBOT_MISMATCH;
    }

    if (tracker->last_accepted_sequence == INT64_MAX) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    int64_t expected = tracker->last_accepted_sequence + 1;
    int64_t received = incoming->sequence_number;

    if (received <= tracker->last_accepted_sequence) {
        return received == tracker->last_accepted_sequence
            ? SEQUENCE_DUPLICATE
            : SEQUENCE_STALE;
    }

    if (received > expected) {
        for (size_t i = 0; i < tracker->pending_count; i++) {
            if (tracker->pending_updates[i].sequence_number == received) {
                return SEQUENCE_DUPLICATE;
            }
        }

        if (tracker->pending_count >= NEXUS_MAX_PENDING_UPDATES) {
            return SEQUENCE_BUFFER_FULL;
        }

        tracker->pending_updates[tracker->pending_count] = *incoming;
        tracker->pending_count++;

        return SEQUENCE_BUFFERED;
    }
    /*
     * First count ALL consecutive updates that can be released.
     * Do not modify tracker state during this check.
     */
    size_t release_count = 1;
    int64_t next_sequence = received;

    while (next_sequence < INT64_MAX) {
        int found = 0;
        int64_t target_sequence = next_sequence + 1;

        for (size_t i = 0; i < tracker->pending_count; i++) {
            if (tracker->pending_updates[i].sequence_number ==
                target_sequence) {
                found = 1;
                break;
            }
        }

        if (!found) {
            break;
        }

        release_count++;
        next_sequence = target_sequence;
    }

    /*
     * Reject without modifying tracker if output is too small.
     */
    if (release_count > accepted_capacity) {
        return SEQUENCE_INVALID_ARGUMENT;
    }

    /*
     * Capacity is sufficient. Now release all updates in order.
     */
    accepted_updates[0] = *incoming;
    size_t output_index = 1;

    tracker->last_accepted_sequence = received;

    while (output_index < release_count) {
        size_t found = tracker->pending_count;

        for (size_t i = 0; i < tracker->pending_count; i++) {
            if (tracker->pending_updates[i].sequence_number ==
                tracker->last_accepted_sequence + 1) {
                found = i;
                break;
            }
        }

        if (found == tracker->pending_count) {
            return SEQUENCE_INVALID_ARGUMENT;
        }

        NexusRobotState next = tracker->pending_updates[found];

        accepted_updates[output_index++] = next;
        tracker->last_accepted_sequence = next.sequence_number;

        tracker->pending_updates[found] =
            tracker->pending_updates[tracker->pending_count - 1];

        tracker->pending_count--;
    }

    *accepted_count = output_index;

    return SEQUENCE_ACCEPTED;
}