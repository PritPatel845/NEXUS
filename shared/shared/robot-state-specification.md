
# NEXUS — Robot State Specification

**Document ID:** NEXUS-SPEC-001  
**Version:** 1.0  
**Status:** Initial Draft  
**Purpose:** Define the common representation of a robot's state across C, Java and Python.

## 1. Objective

All three NEXUS components must interpret robot state identically.

The C runtime, Java platform and Python intelligence layer must not use conflicting field names, data types, status values or validation rules.

## 2. Robot State Model

| Field | Logical type | Required | Constraints |
|---|---|---|---|
| robot_id | String | Yes | Non-empty, unique identifier |
| status | Enum | Yes | IDLE, MOVING, CHARGING, ERROR |
| x | Floating-point | Yes | Finite number, metres |
| y | Floating-point | Yes | Finite number, metres |
| battery | Floating-point | Yes | Between 0 and 100 inclusive |
| timestamp_ms | Signed 64-bit integer | Yes | Non-negative Unix timestamp in milliseconds |
| sequence_number | Signed 64-bit integer | Yes | Non-negative, monotonically increasing per robot |

## 3. Status Definitions

- IDLE: Robot is available and not currently executing movement.
- MOVING: Robot is executing a movement operation.
- CHARGING: Robot is charging its battery.
- ERROR: Robot has detected an operational fault.

Status values are case-sensitive and must match exactly.

## 4. Validation Rules

1. Every required field must be present.
2. robot_id must not be empty or whitespace-only.
3. status must match one of the four permitted values.
4. x and y must be finite numbers.
5. Negative coordinates are permitted because a map may use an origin that places valid positions below zero.
6. battery must be between 0 and 100 inclusive.
7. timestamp_ms and sequence_number must be non-negative.
8. Unknown status values must be rejected.
9. Invalid states must not silently become valid states through automatic correction.

## 5. Update Ordering

Each robot has its own sequence-number progression.

- A new update must have a sequence_number greater than the last accepted update.
- An update with an older or equal sequence number must be rejected as stale or duplicate.
- A sequence number from one robot must not be compared against another robot's sequence number.

## 6. Error Behaviour

Implementations must distinguish at least these error categories:

- Missing required field
- Invalid robot identifier
- Invalid status
- Invalid position
- Invalid battery value
- Invalid timestamp
- Invalid sequence number
- Stale or duplicate update

Invalid input must produce a detectable error.

## 7. Cross-Language Consistency

All three implementations must follow this document.

| Component | Responsibility |
|---|---|
| C | Low-level representation and validation |
| Java | Platform-side representation and validation |
| Python | Intelligence-side representation and validation |

The logical behaviour must remain consistent even when language-specific data types differ.

## 8. Initial Acceptance Criteria

- [ ] Every required field is represented.
- [ ] All permitted statuses are supported.
- [ ] Every validation rule has a corresponding test case.
- [ ] All three languages agree on the contract.
- [ ] Invalid input is rejected.
- [ ] Update ordering is enforced.
- [ ] Design decisions and ambiguities are documented.

## 9. Open Design Questions

- What identifier format should NEXUS use?
- Should robot positions eventually include orientation?
- Should the state model distinguish a robot's operational status from its connectivity status?
- How should the platform handle clock differences between robots?

These questions must be resolved before the contract is frozen.
