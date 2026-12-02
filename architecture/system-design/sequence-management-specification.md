# NEXUS — Sequence Management Specification

**Module:** C Runtime / Distributed Communication  
**Status:** Initial Specification  
**Version:** 1.0

---

## 1. Purpose and Scope

The Sequence Management System ensures that robot state updates are processed in the correct order, without accepting duplicate or stale updates.

Every robot maintains an independent sequence history. The system must support multiple robots simultaneously without allowing communication failures from one robot to affect others.

The system is responsible for:

- Tracking the last accepted sequence number for each robot.
- Rejecting duplicate and stale updates.
- Buffering out-of-order updates.
- Requesting retransmission of missing updates.
- Recovering from retransmission failures through authoritative state snapshots.
- Preventing sequence-number resets across robot restarts.
- Handling buffer overflow and recovery failures safely.

## 2. Per-Robot Sequence Tracking

Each robot must have an independent sequence tracker.

The tracker stores:

- Robot ID.
- Last accepted sequence number.
- Pending out-of-order updates.
- Buffer usage and capacity.
- Recovery status.

Sequence numbers are signed 64-bit integers and must be nonnegative.

Sequence numbers must increase monotonically for each robot.

A robot's sequence history must never be shared with another robot.

## 3. Duplicate Update Handling

A duplicate update occurs when the received sequence number equals the last accepted sequence number.

Example:

- Last accepted sequence: 43.
- Incoming sequence: 43.

Expected behaviour:

1. Reject the duplicate update.
2. Do not modify the current robot state.
3. Do not trigger another state-change event.
4. Record the duplicate for diagnostics.

Duplicate processing must be idempotent.

## 4. Stale Update Handling

A stale update occurs when its sequence number is lower than the last accepted sequence number.

Example:

- Last accepted sequence: 43.
- Incoming sequence: 41.

Expected behaviour:

1. Reject the update.
2. Preserve the currently accepted robot state.
3. Record the stale update.
4. Do not trigger a state-change event.

## 5. Out-of-Order Update Buffering

An out-of-order update occurs when its sequence number is greater than the next expected sequence number.

Example:

- Last accepted sequence: 43.
- Expected sequence: 44.
- Incoming sequence: 45.

Expected behaviour:

1. Temporarily buffer sequence 45.
2. Request retransmission of sequence 44.
3. Continue receiving and buffering subsequent updates within capacity.
4. Process updates only when all preceding sequence numbers are available.

Each robot must have its own pending-update buffer.

Updates from one robot must not block the processing of another robot.

## 6. Retransmission Policy

When a missing sequence number is detected, the system must request retransmission from the robot or its communication layer.

The retransmission policy must include:

- A configurable timeout.
- A bounded retry count.
- Tracking of the missing sequence number.
- Diagnostics for retransmission failures.

If the missing update arrives, buffered updates must be processed in sequence order.

If retransmission repeatedly fails, the system must enter snapshot recovery.

The system must never silently skip a missing sequence number.

Exact timeout and retry values will be established during implementation and testing.

## 7. Buffer Capacity and Overflow

Each robot's pending-update buffer has a maximum capacity of 32 updates.

When the buffer reaches capacity and another out-of-order update arrives:

1. Reject the new update from the buffer.
2. Record a buffer-overflow error.
3. Trigger recovery for the affected robot.
4. Preserve already accepted state.
5. Keep other robots operating normally.

The system must not allocate unlimited memory automatically or silently discard existing buffered updates.

## 8. Snapshot Reconciliation

If retransmission fails, the system must request an authoritative state snapshot.

The snapshot must contain:

- Robot ID.
- Complete authoritative robot state.
- Sequence number represented by that state.

The snapshot must establish a trustworthy sequence baseline.

After receiving and validating the snapshot:

1. Replace the affected robot's state with the authoritative state.
2. Set the last accepted sequence number to the snapshot's sequence number.
3. Discard buffered updates whose sequence numbers are less than or equal to the snapshot sequence.
4. Examine remaining buffered updates.
5. Process only updates that continue the sequence without gaps.
6. Request retransmission or another recovery attempt if a gap remains.

A snapshot must represent the complete state at its declared sequence number. A partial state or unverified sequence baseline must not be used for reconciliation.

## 9. Sequence Persistence Across Restarts

Sequence numbers must survive robot restarts.

Example:

- Last transmitted sequence: 500.
- Robot restarts.
- Next transmitted sequence: 501.

The robot must safely persist or reserve its next sequence number before transmission.

Persistence must prevent accidental reuse of sequence numbers after a crash or power failure.

If sequence continuity cannot be guaranteed:

- The robot must not transmit new state updates.
- It must recover its sequence state before resuming transmission.

The backend must also persist the last accepted sequence number for every robot so that its sequence history survives backend restarts.

## 10. Error Handling and Recovery

The sequence manager must handle:

- Duplicate updates.
- Stale updates.
- Missing updates.
- Retransmission timeouts.
- Retry exhaustion.
- Buffer overflow.
- Invalid snapshots.
- Persistence failures.
- Unknown robot IDs.

Errors must be recorded with sufficient context for debugging, including robot ID, relevant sequence number, and error category.

Recovery must be isolated per robot wherever possible.

An error affecting one robot must not unnecessarily stop the entire fleet.

## 11. Acceptance Criteria

The implementation will be considered acceptable when:

1. Each robot has independent sequence tracking.
2. Valid consecutive updates are accepted.
3. Duplicate updates are rejected without state mutation.
4. Stale updates are rejected.
5. Out-of-order updates are buffered.
6. Missing updates trigger retransmission requests.
7. Buffered updates are processed in correct order after recovery.
8. Each robot's buffer is limited to 32 updates.
9. Buffer overflow triggers controlled recovery.
10. Retry exhaustion triggers snapshot reconciliation.
11. Snapshot reconciliation establishes a trustworthy sequence baseline.
12. Sequence numbers persist across robot restarts.
13. Backend sequence history survives backend restarts.
14. One robot's recovery does not block unrelated robots.
15. All error conditions have corresponding automated tests.

---

**Implementation note:** This specification defines the intended behaviour. Exact timeout values, retry limits, buffer representation, snapshot protocol, and persistence mechanisms must be finalized during implementation and documented before production release.