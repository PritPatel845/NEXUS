# NEXUS — Unified Robot State Specification

**Document ID:** NEXUS-ARCH-001  
**Version:** 1.0  
**Status:** Draft  
**Phase:** 1 — Programming Foundations  
**Milestone:** 1 — Unified Robot State System

---

## 1. Purpose

This document defines the standardized robot-state data contract used across the NEXUS platform.

The C runtime, Java backend, and Python intelligence layer must independently implement this contract and produce consistent validation results.

## 2. Robot Identification

The canonical robot identifier format is:

`NX-NNN`

Examples:
- NX-001
- NX-002
- NX-010
- NX-100

Rules:
- Prefix must be uppercase `NX`.
- Exactly three numeric digits must follow the prefix.
- IDs must be unique across the fleet.
- IDs are immutable after registration.
- Retired IDs cannot be reassigned.

## 3. Robot State Fields

| Field | Data type | Constraints |
|---|---|---|
| robot_id | String | Valid NX-NNN format |
| status | Enum | IDLE, MOVING, CHARGING, ERROR |
| x | Float64 | Finite number, metres |
| y | Float64 | Finite number, metres |
| battery | Float64 | 0–100 inclusive |
| timestamp_ms | Int64 | Non-negative Unix timestamp in milliseconds |
| sequence_number | Int64 | Non-negative signed 64-bit integer |

## 4. Validation Rules

1. Every required field must be present.
2. Robot IDs must follow the canonical format.
3. Status must match one of the four defined enum values.
4. Position coordinates must be finite numbers.
5. Negative coordinates are permitted.
6. Battery percentage must be between 0 and 100 inclusive.
7. Timestamp must be a non-negative integer.
8. Sequence number must be a non-negative integer.

## 5. Update Ordering

Each robot maintains an independent sequence-number history.

An incoming update is accepted only when:

`incoming_sequence_number > last_accepted_sequence_number`

Equal or lower sequence numbers must be rejected.

Sequence numbers are compared independently for each robot.

## 6. Error Categories

The implementation must distinguish:

- MISSING_FIELD
- INVALID_ROBOT_ID
- INVALID_STATUS
- INVALID_POSITION
- INVALID_BATTERY
- INVALID_TIMESTAMP
- INVALID_SEQUENCE_NUMBER
- STALE_OR_DUPLICATE_UPDATE

## 7. Initial Test Cases

| Test ID | Scenario | Expected result |
|---|---|---|
| TC-01 | Valid robot state | Accept |
| TC-02 | Empty robot ID | Reject |
| TC-03 | Unknown status | Reject |
| TC-04 | Battery = -1 | Reject |
| TC-05 | Battery = 101 | Reject |
| TC-06 | Battery = 0 | Accept |
| TC-07 | Battery = 100 | Accept |
| TC-08 | Negative X coordinate | Accept |
| TC-09 | Infinite X coordinate | Reject |
| TC-10 | Missing required field | Reject |
| TC-11 | Negative timestamp | Reject |
| TC-12 | Negative sequence number | Reject |
| TC-13 | Older sequence number | Reject |
| TC-14 | Duplicate sequence number | Reject |

## 8. Cross-Language Requirement

C, Java and Python implementations must follow the same field definitions, constraints, update-ordering rules and test cases.

No language-specific implementation may silently weaken the shared contract.

## 9. Scope Limitations

The initial specification does not yet define:

- Robot orientation
- Velocity and acceleration
- Connectivity state
- Sensor payloads
- Robot hardware configuration
- Clock synchronization and timestamp accuracy

These can be introduced through future versioned changes.

---

**End of Specification — NEXUS-ARCH-001**


## 10. Sequence Number Persistence

Sequence numbers must remain strictly increasing across robot restarts.

### Requirements

- Sequence counters must be stored in persistent storage.
- Restarting a robot must never reset its sequence counter.
- The next transmitted update must use a sequence number greater than the last transmitted update.
- The robot must safely persist or reserve its next sequence number before transmission.
- If sequence continuity cannot be guaranteed, the robot must not transmit updates until recovery.
- The backend must retain the last accepted sequence number independently for each robot.

### Example

If NX-001 last transmitted sequence number 42 before restarting, its next update must have a sequence number greater than 42.

### Failure handling

If persistent sequence data is missing, corrupted or inconsistent, the robot must enter a safe recovery state rather than silently restarting its counter.

## 11. Duplicate Update Handling

NEXUS must reject duplicate robot-state updates.

### Requirements

- Each robot's sequence number must be unique within its update history.
- An update with a sequence number equal to the last accepted sequence number must be rejected.
- Rejected duplicates must not modify the stored robot state.
- Rejected duplicates must not trigger duplicate state-change events.
- Duplicate rejection must be independent for each robot.

### Example

If NX-001 sends sequence number 43 twice:

- First occurrence: Accept.
- Second occurrence: Reject as duplicate.
- Stored robot state remains unchanged after the second occurrence.

This provides idempotent state-update handling under network retransmissi

## 12. Out-of-Order Update Handling and Recovery

NEXUS must preserve ordered processing of robot-state updates.

### Requirements

- Each robot's updates must be processed in strictly increasing sequence-number order.
- An update arriving ahead of the expected sequence number must be temporarily buffered.
- The backend must detect the missing sequence number.
- The backend must request retransmission of the missing update.
- Buffered updates must not modify the accepted robot state until preceding updates have been processed.
- Buffer capacity and waiting duration must be bounded and configurable.
- Out-of-order updates must be handled independently for each robot.

### Timeout and Recovery

If the missing update does not arrive within the configured timeout:

1. Request retransmission of the missing update.
2. Retry according to a configurable bounded retry policy.
3. If retransmission fails, initiate state resynchronization using an authoritative robot-state snapshot.
4. Reconcile the snapshot and sequence history before accepting subsequent updates.
5. Do not silently skip missing sequence numbers.

### Example

Assume NX-001 has last accepted sequence number 43.

- Sequence 45 arrives: Buffer it.
- Sequence 44 is requested.
- Sequence 44 arrives: Accept it.
- Buffered sequence 45 is processed: Accept it.
- If sequence 44 never arrives: Trigger timeout, retransmission and eventually resynchronization if necessary.

### Isolation

A missing update from one robot must not block update processing for other robots.

