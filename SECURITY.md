# Reporting compatibility and security issues

Report the exact revision, target ABI, compiler flags and relevant API
contract. Provide a small reproducer without private files or ROM data.
Use GitHub private vulnerability reporting when available for sensitive
reports. Do not post secrets in public issues. This project has no stable
release or support window yet. Security suites run on GitHub only.

## Automated checks

The hosted Windows security job exercises each installed ABI. A bounded
move must reject insufficient capacity without changing the destination.
The invalid-parameter handler and errno must agree with the result.
A temporary file denies write-attributes access to the runner account.
Narrow and wide time updates must fail without changing its timestamp or
contents. A separate writable control must accept the same timestamp.

Two Windows workers use separate locale and calendar state, contend for
one FILE lock and detach 64 times each. The owner joins them before
shutdown. The test checks slot cleanup and preservation of the last error.
This is a finite concurrency check. The host still owns worker lifetime,
synchronization of native locale changes and shutdown ordering.

The workflow uses read-only repository access. Test programs and their
support imports stay out of distribution ZIPs. See
[reproduction](docs/reproduction.md#continuous-integration) for the
separate functional checks and artifact verification.
