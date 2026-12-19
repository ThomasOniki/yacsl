#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)

#include "yacsl/os/process.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/stack_array.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/os/posix/errno.hpp"
#include "yacsl/os/posix/oflag.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/type_aliases.hpp"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#if __has_include(<AvailabilityMacros.h>)
#include <AvailabilityMacros.h>
#endif

namespace yacsl::os {

using Type = Process::StdioType;
using enum Type;

static constexpr auto TYPE_FILE       = Type{254};
static constexpr auto TYPE_OTHER_PIPE = Type{255};

namespace {
struct State {
  alignas(64) posix_spawn_file_actions_t file_actions;
  Process::SpawnOpts const*      opts;
  containers::StackArray<int, 2> stdin_pipe;
  containers::StackArray<int, 2> stdout_pipe;
  containers::StackArray<int, 2> stderr_pipe;
};
} // namespace

static void check_return(int value, debug::SourceLocation location =
                                        debug::SourceLocation::current()) {
  debug::assert_(value == 0, "Posix function failed at {}:\n{}", location,
                 posix::errno_str(value));
}

// NOLINTNEXTLINE(readability-make-member-function-const)
usize Process::Output::read(this Output&      self,
                            ranges::Slice<u8> buffer) noexcept {
  return static_cast<usize>(
      posix::try_unix(::read(self._handle, buffer.data(), buffer.len())));
}

// NOLINTNEXTLINE(readability-make-member-function-const)
void Process::Input::write(this Input&             self,
                           ranges::Slice<u8 const> bytes) noexcept {
  auto written = static_cast<usize>(
      posix::try_unix(::write(self._handle, bytes.data(), bytes.len())));
  while (written < bytes.len()) {
    written += static_cast<usize>(posix::try_unix(
        ::write(self._handle, &bytes[written], bytes.len() - written)));
  }
}

static void redirect_child_stdio_to_file(posix_spawn_file_actions_t* actions,
                                         fs::OpenFlags         flags,
                                         char const*                 path,
                                         int stream) noexcept {
  int oflag =
      posix::to_oflag(flags | fs::OpenFlags::Inheritable |
                      (stream == STDIN_FILENO ? fs::OpenFlags::Read
                                              : fs::OpenFlags::Write));

  check_return(
      posix_spawn_file_actions_addopen(actions, stream, path, oflag, 0644));
}

void Process::open_files(this Process& self, void* pvoid_state) noexcept {
  State& state = *static_cast<State*>(pvoid_state);
  if (self._stdin_type == TYPE_FILE) {
    redirect_child_stdio_to_file(
        &state.file_actions, state.opts->input._file_info.flags,
        state.opts->input._file_info.path, STDIN_FILENO);
  } else if (self._stdin_type == Null) {
    redirect_child_stdio_to_file(&state.file_actions, fs::OpenFlags::None,
                                 "/dev/null", STDIN_FILENO);
  }
  if (self._stdout_type == TYPE_FILE) {
    redirect_child_stdio_to_file(
        &state.file_actions, state.opts->output._file_info.flags,
        state.opts->output._file_info.path, STDOUT_FILENO);
  } else if (self._stdout_type == Null) {
    redirect_child_stdio_to_file(&state.file_actions, fs::OpenFlags::None,
                                 "/dev/null", STDOUT_FILENO);
  }
  if (self._stderr_type == TYPE_FILE) {
    redirect_child_stdio_to_file(
        &state.file_actions, state.opts->error._file_info.flags,
        state.opts->error._file_info.path, STDERR_FILENO);
  } else if (self._stderr_type == Null) {
    redirect_child_stdio_to_file(&state.file_actions, fs::OpenFlags::None,
                                 "/dev/null", STDERR_FILENO);
  }
}

void Process::create_pipes(this Process& self, void* pvoid_state) noexcept {
  // NOLINTBEGIN(android-cloexec-pipe)
  State& state = *static_cast<State*>(pvoid_state);
  if (self._stdin_type == Pipe) {
    posix::try_unix(::pipe(state.stdin_pipe.data()));
    self._stdin_input._handle = state.stdin_pipe[1];
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.stdin_pipe[0], STDIN_FILENO));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stdin_pipe[0]));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stdin_pipe[1]));
  } else if (self._stdin_type == TYPE_OTHER_PIPE) {
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.opts->input._other_pipe_handle,
        STDIN_FILENO));
    check_return(posix_spawn_file_actions_addclose(
        &state.file_actions, state.opts->input._other_pipe_handle));
  }
  if (self._stdout_type == Pipe) {
    posix::try_unix(::pipe(state.stdout_pipe.data()));
    self._stdout_output._handle = state.stdout_pipe[0];
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.stdout_pipe[1], STDOUT_FILENO));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stdout_pipe[0]));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stdout_pipe[1]));
  } else if (self._stdout_type == TYPE_OTHER_PIPE) {
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.opts->output._other_pipe_handle,
        STDOUT_FILENO));
    check_return(posix_spawn_file_actions_addclose(
        &state.file_actions, state.opts->output._other_pipe_handle));
  }
  if (self._stderr_type == Pipe) {
    posix::try_unix(::pipe(state.stderr_pipe.data()));
    self._stderr_output._handle = state.stderr_pipe[0];
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.stderr_pipe[1], STDERR_FILENO));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stderr_pipe[0]));
    check_return(posix_spawn_file_actions_addclose(&state.file_actions,
                                                   state.stderr_pipe[1]));
  } else if (self._stderr_type == TYPE_OTHER_PIPE) {
    check_return(posix_spawn_file_actions_adddup2(
        &state.file_actions, state.opts->error._other_pipe_handle,
        STDERR_FILENO));
    check_return(posix_spawn_file_actions_addclose(
        &state.file_actions, state.opts->error._other_pipe_handle));
  }
  // NOLINTEND(android-cloexec-pipe)
}

void Process::cleanup_after_spawn(this Process& self,
                                  void*         pvoid_state) noexcept {
  State& state = *static_cast<State*>(pvoid_state);
  check_return(posix_spawn_file_actions_destroy(&state.file_actions));

  if (self._stdin_type == Pipe) {
    posix::try_unix(close(state.stdin_pipe[0]));
  } else if (self._stdin_type == TYPE_OTHER_PIPE) {
    posix::try_unix(close(state.opts->input._other_pipe_handle));
  }
  if (self._stdout_type == Pipe) {
    posix::try_unix(close(state.stdout_pipe[1]));
  } else if (self._stdout_type == TYPE_OTHER_PIPE) {
    posix::try_unix(close(state.opts->output._other_pipe_handle));
  }
  if (self._stderr_type == Pipe) {
    posix::try_unix(close(state.stderr_pipe[1]));
  } else if (self._stderr_type == TYPE_OTHER_PIPE) {
    posix::try_unix(close(state.opts->error._other_pipe_handle));
  }
}

#ifndef _GNU_SOURCE
extern "C" char** environ;
#endif

containers::Result<Process, Process::SpawnError>
Process::spawn(char const* const* argv, SpawnOpts const& opts) noexcept {
  Process spawned;
  spawned._stdin_type  = opts.input._type;
  spawned._stdout_type = opts.output._type;
  spawned._stderr_type = opts.error._type;

  State state = {
      .file_actions = {},
      .opts         = &opts,
      .stdin_pipe   = {-1, -1},
      .stdout_pipe  = {-1, -1},
      .stderr_pipe  = {-1, -1},
  };

  check_return(posix_spawn_file_actions_init(&state.file_actions));

  if (opts.cwd.data() != nullptr) {
#if defined(MAC_OS_X_VERSION_MIN_REQUIRED) &&                                  \
    MAC_OS_X_VERSION_MIN_REQUIRED >= __MAC_26_0
    posix_spawn_file_actions_addchdir(&state.file_actions,
                                      containers::String(opts.cwd).c_str());
#else
    posix_spawn_file_actions_addchdir_np(&state.file_actions,
                                         containers::String(opts.cwd).c_str());
#endif
  }

  spawned.open_files(&state);
  spawned.create_pipes(&state);

  pid_t pid = 0;

  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  auto const* argv_mut = const_cast<char* const*>(argv);

  int result = posix_spawnp(&pid, argv[0], &state.file_actions, nullptr,
                            argv_mut, environ);
  if (result == ENOENT) {
    return SpawnError::NotFound;
  }
  debug::assert_(result == 0, "posix_spawnp failed: {}",
                 posix::errno_str(result));
  spawned._handle = pid;

  spawned.cleanup_after_spawn(&state);
  return spawned;
}

static containers::String drain_pipe(Process::Output* output) noexcept {
  containers::String data;
  ranges::Slice<u8>  bytes =
      ranges::Slice<char>(data.grow(PIPE_BUF), PIPE_BUF).bytes();
  usize result = output->read(bytes);
  while (result != 0) {
    bytes  = ranges::Slice<char>(data.grow(result), PIPE_BUF).bytes();
    result = output->read(bytes);
  }
  return data.resize(data.len() - PIPE_BUF);
}

void Process::cleanup_before_wait(this Process& self,
                                  ExitStatus*   status) noexcept {
  if (self._stdin_type == Pipe && self._stdin_input._handle != -1) {
    posix::try_unix(close(self._stdin_input._handle));
    self._stdin_input._handle = -1;
  }
  if (self._stdout_type == Pipe && self._stdout_output._handle != -1) {
    status->unread_stdout = drain_pipe(&self._stdout_output);
    posix::try_unix(close(self._stdout_output._handle));
    self._stdout_output._handle = -1;
  }
  if (self._stderr_type == Pipe && self._stderr_output._handle != -1) {
    status->unread_stderr = drain_pipe(&self._stderr_output);
    posix::try_unix(close(self._stderr_output._handle));
    self._stderr_output._handle = -1;
  }
}

// NOLINTNEXTLINE(readability-make-member-function-const)
Process::ExitStatus Process::wait(this Process& self) noexcept {
  ExitStatus status = {
      .unread_stdout = "",
      .unread_stderr = "",
      .exit_code     = 0,
      .signal        = Signal{0},
      .stopped       = Signal{0},
  };
  if (self._handle == -1) {
    return status;
  }

  self.cleanup_before_wait(&status);

  int info = 0;
  posix::try_unix(waitpid(static_cast<pid_t>(self._handle), &info, 0));

  self._handle = -1;

  if (WIFEXITED(info)) {
    status.exit_code = static_cast<u8>(WEXITSTATUS(info));
  }
  if (WIFSIGNALED(info)) {
    status.signal = Signal(WTERMSIG(info));
  }
  if (WIFSTOPPED(info)) {
    status.stopped = Signal(WSTOPSIG(info));
  }

  return status;
}

// NOLINTNEXTLINE(readability-make-member-function-const)
void Process::send_signal(this Process& self, Signal signal) noexcept {
  debug::assert_(self._handle == -1,
                 "Tried to send_signal to a Process that isn't running.");
  posix::try_unix(
      kill(static_cast<pid_t>(self._handle), static_cast<int>(signal)));
  self._handle = -1;
}

} // namespace yacsl::os

#endif
