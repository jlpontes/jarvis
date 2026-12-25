#include "jarvis/mac/process.hpp"

#include <array>
#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace jarvis::mac {

RunResult run_program(const std::vector<std::string>& argv) {
    RunResult result;
    if (argv.empty()) {
        return result;
    }

    std::array<int, 2> pipe_fds{};
    if (pipe(pipe_fds.data()) != 0) {
        return result;
    }

    // No processo filho: a saída padrão vai para o pipe, e as pontas originais são fechadas.
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_adddup2(&files, pipe_fds[1], STDOUT_FILENO);
    posix_spawn_file_actions_addclose(&files, pipe_fds[0]);
    posix_spawn_file_actions_addclose(&files, pipe_fds[1]);

    // posix_spawn é uma API de C: quer char* terminado em nullptr. Ela não altera os textos.
    std::vector<char*> args;
    args.reserve(argv.size() + 1);
    for (const std::string& arg : argv) {
        args.push_back(const_cast<char*>(arg.c_str()));
    }
    args.push_back(nullptr);

    pid_t pid = 0;
    const int spawned = posix_spawn(&pid, args[0], &files, nullptr, args.data(), environ);
    posix_spawn_file_actions_destroy(&files);
    close(pipe_fds[1]);

    if (spawned != 0) {
        close(pipe_fds[0]);
        return result;
    }

    std::array<char, 512> buffer{};
    while (true) {
        const ssize_t count = read(pipe_fds[0], buffer.data(), buffer.size());
        if (count > 0) {
            result.output.append(buffer.data(), static_cast<std::size_t>(count));
        } else if (count == 0 || errno != EINTR) {
            break;
        }
    }
    close(pipe_fds[0]);

    int status = 0;
    while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {
    }
    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    }
    return result;
}

}  // namespace jarvis::mac
