#include "checker_utils.h"

std::pair<int, std::string> readInt(std::ifstream& in, int l, int r, const std::string& name) {
    int x; in >> x;
    if (in.fail()) {
        return std::make_pair(0, "Can't read any further, blocked at " + name + ".");
    }

    if (x < l || x > r) {
        return std::make_pair(0, name + " is not in the interval [" + std::to_string(l) + ", " + std::to_string(r) + "].");
    }

    return std::make_pair(x, "");
}

std::pair<std::string, std::string> readString(std::ifstream& in, const std::vector<std::string>& allowed, const std::string& name) {
    std::string s; in >> s;
    if (in.fail()) {
        return std::make_pair("", "Can't read any further, blocked at " + name + ".");
    }

    if (!allowed.empty() && std::find(allowed.begin(), allowed.end(), s) == allowed.end()) {
        std::string t;
        for (const std::string &u: allowed) t += u + ", ";
        t += ": " + s;
        return std::make_pair("", name + " is not in " + t);
    }

    return std::make_pair(s, "");
}

std::string execute_with_string_io(std::string command, const std::string& input_data) {
    ///0: Read end of pipe, 1: Write end of pipe
    int input_pipe[2];  ///Parent writes to input_pipe[1] (Child reads from stdin)
    int output_pipe[2]; ///Child writes to output_pipe[1] (Parent reads from stdout)

    assert(pipe(input_pipe) != -1 && pipe(output_pipe) != -1);

    pid_t pid = fork();
    assert(pid != -1);

    if (pid == 0) {
        ///Child Process
        close(input_pipe[1]); close(output_pipe[0]);

        dup2(input_pipe[0], STDIN_FILENO); close(input_pipe[0]); ///Redirect stdin to the read end of the input pipe
        dup2(output_pipe[1], STDOUT_FILENO); close(output_pipe[1]); ///Redirect stdout to the write end of the output pipe

        execl("/bin/sh", "sh", "-c", command.c_str(), (char *)nullptr);
        exit(EXIT_FAILURE);
    }

    close(input_pipe[0]); close(output_pipe[1]);

    write(input_pipe[1], input_data.c_str(), input_data.size());
    close(input_pipe[1]);

    std::string output_data;
    char buffer[4096];
    std::fill(buffer, buffer + sizeof(buffer), '\0');
    ssize_t bytes_read;
    while ((bytes_read = read(output_pipe[0], buffer, sizeof(buffer) - 1)) > 0) {
        output_data += buffer;
        std::fill(buffer, buffer + sizeof(buffer), '\0');
    }
    close(output_pipe[0]);

    int status;
    waitpid(pid, &status, 0);

    while (!output_data.empty() && output_data.back() == '\n') output_data.pop_back();

    return output_data;
}
