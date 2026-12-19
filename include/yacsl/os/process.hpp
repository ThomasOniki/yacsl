#pragma once

#ifndef __EMSCRIPTEN__
#include "yacsl/compiler/attributes.hpp"
#include "yacsl/compiler/export.hpp"
#include "yacsl/containers/result.hpp"
#include "yacsl/containers/string.hpp"
#include "yacsl/containers/vector.hpp"
#include "yacsl/debug/assert.hpp"
#include "yacsl/fs/file.hpp"
#include "yacsl/meta/concepts.hpp"
#include "yacsl/ranges/initializer_list.hpp"
#include "yacsl/ranges/slice.hpp"
#include "yacsl/ranges/string_view.hpp"
#include "yacsl/type_aliases.hpp"
#include "yacsl/utils/nil.hpp"
#include <stdint.h>

namespace yacsl::os {

class Process {
public:
  class Input;
  class Output;

  enum class StdioType : u8 {
    Null,
    Inherit,
    Pipe,
  };

private:
  template <bool IsInput> class StdioInit {
  public:
    constexpr StdioInit() noexcept = default;

    constexpr StdioInit(StdioType type) noexcept : _type(type) {}

    constexpr StdioInit(Input& pipe) noexcept
      requires(!IsInput)
        : _type(TYPE_OTHER_PIPE), _other_pipe_handle(pipe._handle) {
      pipe._handle = fs::NIL_HANDLE;
    }

    constexpr StdioInit(Output& pipe) noexcept
      requires IsInput
        : _type(TYPE_OTHER_PIPE), _other_pipe_handle(pipe._handle) {
      pipe._handle = fs::NIL_HANDLE;
    }

    constexpr StdioInit(char const* path, fs::OpenFlags flags) noexcept
        : _type(TYPE_FILE), _file_info{.path = path, .flags = flags} {}
    constexpr StdioInit(ranges::StringView  path,
                        fs::OpenFlags flags) noexcept
        : _type(TYPE_FILE),
          _file_info{
              .path =
                  containers::GenericString<char, 0,
                                            memory::MainArenaAllocator>(path)
                      .c_str(),
              .flags = flags,
          } {}

  private:
    friend class Process;

    StdioType _type = StdioType::Null;
    struct FileInfo {
      alignas(16) char const* path = nullptr;
      fs::OpenFlags flags    = fs::OpenFlags::None;
    };
    union {
      FileInfo     _file_info;
      fs::Handle _other_pipe_handle;
      utils::Nil       _dummy = utils::NIL;
    };

    static constexpr auto TYPE_FILE       = StdioType{254};
    static constexpr auto TYPE_OTHER_PIPE = StdioType{255};
  };

public:
  class Input {
  public:
    void write(this Input&             self,
               ranges::Slice<u8 const> bytes) noexcept YACSL_API;

    ~Input() noexcept = default;

    using Init = StdioInit<true>;
    using enum StdioType;

  private:
    friend class Process;

    Input() noexcept                                          = default;
    Input(Input const&) noexcept                              = default;
    Input(Input&&) noexcept                                   = default;
    Input& operator=(this Input& self, Input const&) noexcept = default;
    Input& operator=(this Input& self, Input&&) noexcept      = default;

  private:
    fs::Handle _handle = fs::NIL_HANDLE;
  };

  class Output {
  public:
    ~Output() noexcept = default;

    // returns 0 on EOF, between 1 and buffer.len() when sucessful.
    usize read(this Output& self, ranges::Slice<u8> buffer) noexcept YACSL_API;

    using Init = StdioInit<false>;
    using enum StdioType;

  private:
    friend class Process;

    Output() noexcept                                       = default;
    Output(Output const&) noexcept                          = default;
    Output(Output&&) noexcept                               = default;
    Output& operator=(this Output&, Output const&) noexcept = default;
    Output& operator=(this Output&, Output&&) noexcept      = default;

  private:
    fs::Handle _handle = fs::NIL_HANDLE;
  };

  Process() noexcept = default;
  ~Process() noexcept { wait(); }

  Process(Process const&)                           = delete;
  Process& operator=(this Process&, Process const&) = delete;

  Process(Process&& other) noexcept
      : _handle(other._handle), _stdin_type(other._stdin_type),
        _stdout_type(other._stdout_type), _stderr_type(other._stderr_type),
        _stdin_input(memory::move(other._stdin_input)),
        _stdout_output(memory::move(other._stdout_output)),
        _stderr_output(memory::move(other._stderr_output)) {
    other._handle = NIL_PROCESS_HANDLE;
  }

  Process& operator=(this Process& self YACSL_LIFETIMEBOUND,
                     Process&&          other) noexcept {
    debug::assert_(self._handle == NIL_PROCESS_HANDLE,
                   "Tried to memory::move assign an active Process instance.");
    self._handle        = other._handle;
    self._stdin_type    = other._stdin_type;
    self._stdout_type   = other._stdout_type;
    self._stderr_type   = other._stderr_type;
    self._stdin_input   = memory::move(other._stdin_input);
    self._stdout_output = memory::move(other._stdout_output);
    self._stderr_output = memory::move(other._stderr_output);
    other._handle       = NIL_PROCESS_HANDLE;
    return self;
  }

  enum class SpawnError : u8 {
    NotFound = 1,
  };

  struct SpawnOpts {
    Input::Init        input  = Input::Null;
    Output::Init       output = Output::Null;
    Output::Init       error  = Output::Null;
    ranges::StringView cwd    = {nullptr, 0UZ};
  };

  [[nodiscard]] static containers::Result<Process, SpawnError>
  spawn(char const* const* argv, SpawnOpts const& opts) noexcept YACSL_API;

  [[nodiscard]] static containers::Result<Process, SpawnError>
  spawn(ranges::InitializerList<char const*> argv,
        SpawnOpts const&                     stdio) noexcept {
    containers::Vector<char const*, 6> cstrs;
    cstrs.reserve(argv.size());
    for (char const* str : argv) {
      cstrs.push(str);
    }
    cstrs.push(nullptr);
    return spawn(cstrs.data(), stdio);
  }

  [[nodiscard]] static containers::Result<Process, SpawnError>
  spawn(ranges::InitializerList<ranges::StringView> argv,
        SpawnOpts const&                            stdio) noexcept {
    return spawn<ranges::InitializerList<ranges::StringView>>(argv, stdio);
  }

  template <meta::RangeOf<ranges::StringView> Range>
  [[nodiscard]] static containers::Result<Process, SpawnError>
  spawn(Range const& argv, SpawnOpts const& stdio) noexcept {
    containers::Vector<containers::GenericString<char, 16>, 6> cstrs(argv);
    containers::Vector<char const*, 6>                         cstr_ptrs;
    cstr_ptrs.reserve(cstrs.len() + 1);
    for (auto& cstr : cstrs) {
      cstr_ptrs.push(cstr.c_str());
    }
    cstr_ptrs.push(nullptr);
    return spawn(cstr_ptrs.data(), stdio);
  }

  enum class Signal : u8 {
    SigHup  = 1,  // terminate process    terminal line hangup
    SigInt  = 2,  // terminate process    interrupt program
    SigQuit = 3,  // create core image    quit program
    SigIll  = 4,  // create core image    illegal instruction
    SigTrap = 5,  // create core image    trace trap
    SigAbrt = 6,  // create core image    abort program (formerly SIGIOT)
    SigEmt  = 7,  // create core image    emulate instruction executed
    SigFpe  = 8,  // create core image    floating-point exception
    SigKill = 9,  // terminate process    kill program
    SigBus  = 10, // create core image    bus error
    SigSegv = 11, // create core image    segmentation violation
    SigSys  = 12, // create core image    non-existent system call invoked
    SigPipe = 13, // terminate process    write on a pipe with no reader
    SigAlrm = 14, // terminate process    real-time timer expired
    SigTerm = 15, // terminate process    software termination signal
    SigUrg  = 16, // discard signal       urgent condition present on socket
    SigStop = 17, // stop process         stop (cannot be caught or ignored)
    SigTstp = 18, // stop process         stop signal generated from keyboard
    SigCont = 19, // discard signal       continue after stop
    SigChld = 20, // discard signal       child status has changed
    SigTtin = 21, // stop process         background read attempted from control
                  // terminal
    SigTtou = 22, // stop process         background write attempted to control
                  // terminal
    SigIo   = 23, // discard signal       I/O is possible on a descriptor (see
                  // fcntl(2))
    SigXcpu =
        24, // terminate process    cpu time limit exceeded (see setrlimit(2))
    SigXfsz =
        25, // terminate process    file size limit exceeded (see setrlimit(2))
    SigVtalrm =
        26, // terminate process    virtual time alarm (see setitimer(2))
    SigProf =
        27, // terminate process    profiling timer alarm (see setitimer(2))
    SigWinch = 28, // discard signal       Window size change
    SigInfo  = 29, // discard signal       status request from keyboard
    SigUsr1  = 30, // terminate process    User defined signal 1
    SigUsr2  = 31, // terminate process    User defined signal 2
  };
  struct ExitStatus {
    alignas(64) containers::String unread_stdout;
    containers::String unread_stderr;
    u32                exit_code;
    Signal             signal;
    Signal             stopped;
  };

  ExitStatus wait(this Process& self) noexcept YACSL_API;

  void send_signal(this Process& self, Signal signal) noexcept YACSL_API;

  template <typename Self>
  auto&& get_stdin(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._stdin_input;
  }
  template <typename Self>
  auto&& get_stdout(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._stdout_output;
  }
  template <typename Self>
  auto&& get_stderr(this Self&& self YACSL_LIFETIMEBOUND) noexcept {
    return memory::forward<Self>(self)._stderr_output;
  }

private:
  void create_pipes(this Process& self, void* pvoid_state) noexcept;
  void open_files(this Process& self, void* pvoid_state) noexcept;
  void cleanup_after_spawn(this Process& self, void* pvoid_state) noexcept;
  void cleanup_before_wait(this Process& self, ExitStatus* status) noexcept;

private:
#ifdef _WIN32
  using Handle                               = void*;
  static constexpr Handle NIL_PROCESS_HANDLE = nullptr;
#else
  using Handle                               = intmax_t;
  static constexpr Handle NIL_PROCESS_HANDLE = -1;
#endif

  Handle    _handle      = NIL_PROCESS_HANDLE;
  StdioType _stdin_type  = Input::Inherit;
  StdioType _stdout_type = Output::Inherit;
  StdioType _stderr_type = Output::Inherit;

  Input  _stdin_input;
  Output _stdout_output;
  Output _stderr_output;

#ifdef _WIN32
  u32 _group = 0;
#endif
};

} // namespace yacsl::os

#endif
