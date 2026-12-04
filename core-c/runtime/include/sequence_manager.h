
#ifndef NEXUS_SEQUENCE_MANAGER_H
#define NEXUS_SEQUENCE_MANAGER_H

#include <stddef.h>
#include <stdint.h>

#include "robot_state.h"

#define NEXUS_MAX_PENDING_UPDATES 32

typedef struct {
    char robot_id[7];

    int64_t last_accepted_sequence;

    NexusRobotState pending_updates[NEXUS_MAX_PENDING_UPDATES];

    size_t pending_count;

} RobotSequenceTracker;

typedef enum {
    SEQUENCE_ACCEPTED,
    SEQUENCE_BUFFERED,
    SEQUENCE_DUPLICATE,
    SEQUENCE_STALE,
    SEQUENCE_BUFFER_FULL,
    SEQUENCE_INVALID_ARGUMENT,
    SEQUENCE_ROBOT_MISMATCH
} SequenceResult;

SequenceResult sequence_tracker_init(
    RobotSequenceTracker *tracker,
    const char *robot_id,
    int64_t initial_sequence
);


SequenceResult sequence_tracker_process(
    RobotSequenceTracker *tracker,
    const NexusRobotState *incoming,
    NexusRobotState *accepted_updates,
    size_t accepted_capacity,
    size_t *accepted_count
);


#endif


