#include "shim.h"

#include <signal.h>
#include <string.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <malloc/malloc.h>
#elif defined(__GLIBC__)
#include <malloc.h>
#endif

int sysl_uv_tcp_bind(uv_tcp_t *handle, const struct sockaddr *addr, unsigned int flags) {
  if ((flags & SYSL_UV_TCP_REUSEPORT) != 0 && uv_version() < 0x013100) return UV_ENOTSUP;

  return uv_tcp_bind(handle, addr, flags);
}

int sysl_uv_thread_setname(const char *name) {
#if UV_VERSION_HEX >= 0x013200
  return uv_thread_setname(name);
#else
  (void)name;
  return UV_ENOSYS;
#endif
}

int sysl_uv_thread_getname(uv_thread_t *tid, char *name, size_t size) {
#if UV_VERSION_HEX >= 0x013200
  return uv_thread_getname(tid, name, size);
#else
  (void)tid;
  (void)name;
  (void)size;
  return UV_ENOSYS;
#endif
}

void sysl_uv_buf_set(uv_buf_t *buf, char *base, size_t len) {
  buf->base = base;
  buf->len = len;
}

/* `uv_buf_t.base` is a plain `char *` with no const form, though a write only reads through it.
 * This is the one place a const input is stored into one, and the sysl side never writes through a
 * buffer set this way. */
void sysl_uv_buf_set_const(uv_buf_t *buf, const char *base, size_t len) {
  buf->base = (char *)base;
  buf->len = len;
}

char *sysl_uv_buf_base(const uv_buf_t *buf) { return buf->base; }

size_t sysl_uv_buf_len(const uv_buf_t *buf) { return buf->len; }

int sysl_uv_sockaddr_family(const struct sockaddr *addr) { return addr->sa_family; }

/* Host byte order, which is what a caller means by "which port".  The two families keep it in the
 * same place and in the same order, so one branch answers for both. */
int sysl_uv_sockaddr_port(const struct sockaddr *addr) {
  if (addr->sa_family == AF_INET)
    return ntohs(((const struct sockaddr_in *)addr)->sin_port);

  if (addr->sa_family == AF_INET6)
    return ntohs(((const struct sockaddr_in6 *)addr)->sin6_port);

  return 0;
}

void sysl_uv_hints_init(struct addrinfo *hints, int family, int socktype, int protocol, int flags) {
  memset(hints, 0, sizeof(*hints));
  hints->ai_family = family;
  hints->ai_socktype = socktype;
  hints->ai_protocol = protocol;
  hints->ai_flags = flags;
}

const struct addrinfo *sysl_uv_ai_next(const struct addrinfo *ai) { return ai->ai_next; }

int sysl_uv_ai_family(const struct addrinfo *ai) { return ai->ai_family; }

int sysl_uv_ai_socktype(const struct addrinfo *ai) { return ai->ai_socktype; }

int sysl_uv_ai_protocol(const struct addrinfo *ai) { return ai->ai_protocol; }

const struct sockaddr *sysl_uv_ai_addr(const struct addrinfo *ai) { return ai->ai_addr; }

size_t sysl_uv_ai_addrlen(const struct addrinfo *ai) { return (size_t)ai->ai_addrlen; }

const char *sysl_uv_ai_canonname(const struct addrinfo *ai) { return ai->ai_canonname; }

void sysl_uv_ignore_sigpipe(void) { signal(SIGPIPE, SIG_IGN); }

int sysl_uv_loop_configure(uv_loop_t *loop, int option, int value) {
  return uv_loop_configure(loop, (uv_loop_option)option, value);
}

void sysl_uv_stdio_set_fd(uv_stdio_container_t *stdio, int i, int flags, int fd) {
  stdio[i].flags = (uv_stdio_flags)flags;
  stdio[i].data.fd = fd;
}

void sysl_uv_stdio_set_stream(uv_stdio_container_t *stdio, int i, int flags, uv_stream_t *stream) {
  stdio[i].flags = (uv_stdio_flags)flags;
  stdio[i].data.stream = stream;
}

void sysl_uv_thread_self(uv_thread_t *out) { *out = uv_thread_self(); }

int sysl_uv_thread_create_ex(uv_thread_t *tid, unsigned int flags, size_t stack_size,
                             uv_thread_cb entry, void *arg) {
  uv_thread_options_t options;

  memset(&options, 0, sizeof(options));
  options.flags = flags;
  options.stack_size = stack_size;

  return uv_thread_create_ex(tid, &options, entry, arg);
}

size_t sysl_uv_default_path(char *buf, size_t size) {
#ifdef _CS_PATH
  return confstr(_CS_PATH, buf, size);
#else
  (void)buf;
  (void)size;
  return 0;
#endif
}

size_t sysl_uv_heap_in_use(void) {
#if defined(__APPLE__)
  return mstats().bytes_used;
#elif defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 33))
  return mallinfo2().uordblks;
#else
  return 0;
#endif
}
