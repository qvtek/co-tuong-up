// C interface for the app shells (Android JNI, desktop Rust). Requests run one at a time on a
// background thread; every reply line goes to the callback with the channel it belongs to.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef void (*ctu_callback)(int channel, const char* line, void* user);
void ctu_init(ctu_callback cb, void* user);
// Queue a request (JSON text, as the page posts to its worker) on a channel.
void ctu_post(int channel, const char* request);
// Drop queued requests of the channel and stop its running search (it still replies with a move).
void ctu_stop(int channel);
int ctu_threads(void);
#ifdef __cplusplus
}
#endif
