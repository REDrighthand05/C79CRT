# Phase 9 reconnect evidence

Date: 2026-07-19

The bounded black-box test started one `c79d.exe`, opened a first `c79-crt.exe`, closed it cleanly, opened a second display process, and closed it cleanly. The host remained alive for both sessions and emitted no stderr.

```text
c79d host started; waiting for C79 CRT protocol v2
snapshot sent for display session 1
display disconnected; waiting to reconnect
snapshot sent for display session 2
display disconnected; waiting to reconnect
c79d stopped after 2 display session(s)
```

Acceptance:

- first display exit: 0;
- second display exit: 0;
- distinct snapshot sessions: 2;
- disconnects observed: 2;
- host errors: none.

This proves the display process can disappear and be reconstructed without terminating the host process.
