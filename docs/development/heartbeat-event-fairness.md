<!-- SPDX-FileCopyrightText: (C) 2027 Deskflow Developers -->
<!-- SPDX-License-Identifier: MIT -->

# Heartbeat timer fairness under queued input

## Reported behavior and limits

A macOS server and Windows client can remain connected while the remote mouse
briefly moves and then stops. The Windows input process was already elevated.
During failures the client repeatedly reported `server is dead` followed by
`server is not responding`, while the server reported a TLS socket failure and
accepted a replacement connection. The client also recovered without disabling
clipboard sharing. These observations establish a heartbeat timeout, but do not
identify whether transport, event scheduling, or another synchronous operation
caused it.

The protocol sends a keepalive every three seconds and considers three missed
keepalives a timeout. Clipboard messages, mouse input, and keepalive timers use
the same event queue. Previously, `EventQueue::processEvent()` inspected expired
timers only while the buffered event queue was empty. A buffer that remained
nonempty could therefore postpone a keepalive indefinitely.

## Scheduling change

When a timer is overdue and a buffered event is ready, allow one buffered event
first, then one timer. Continue alternating while both remain ready. Preserve
buffered FIFO order and the existing behavior when only timers are ready.

The first buffered handler can reset or delete an overdue heartbeat alarm.
Inspect the timer queue again afterward; do not retain a timer pointer across
handlers. A buffer replacement resets the fairness state. This provides
progress for both input and timers, rather than unconditionally prioritizing
either class.

This does not make synchronous clipboard reads nonblocking, reserve network
bandwidth for input, or ensure an alarm cannot expire before an acknowledgment
deep in a backlog. It is a bounded scheduling fix, not proof that the reported
intermittent failure is resolved. Clipboard sharing remains available.

## Validation and follow-up

`EventQueueTests` covers an overdue timer with a continuously nonempty event
buffer, timer deletion by a buffered handler, and fairness when both buffered
events and timers are pending. The regression must fail against the original
implementation and pass with this change.

On the affected computers, keep clipboard sharing enabled and compare at least
twelve seconds of idle time with twelve seconds of continuous mouse movement,
then repeat screen transitions and text/image clipboard transfers. Capture both
ends' debug logs if the client still times out. A successful local queue test
does not replace this two-computer validation.
