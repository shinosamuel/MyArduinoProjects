/**
 * @file gpio_controller.cpp
 * @brief libgpiod-backed implementation of GpioController.
 *
 * This kernel does not expose the legacy /sys/class/gpio sysfs interface and no
 * libgpiod development headers are installed, so GPIO lines are driven through
 * the libgpiod v2 command-line tools (gpioset / gpioget), launched via
 * fork/exec (never a shell). Line ownership follows libgpiod semantics: a line
 * is released as soon as the process that requested it exits — hence pulse() is
 * momentary while write() keeps a background gpioset alive to hold a level.
 */

#include "gpio_controller.hpp"

#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <cerrno>
#include <csignal>

#include <unistd.h>
#include <sys/wait.h>

// Bind the controller to a GPIO chip (e.g. "gpiochip1"). No hardware is touched
// until a line operation is invoked.
GpioController::GpioController(std::string chip) : chip_(std::move(chip)) {}

// Destructor: release every line still held by write() so no background gpioset
// process is left running after the controller is gone.
GpioController::~GpioController() {
    // Release any lines still held by write() so their background gpioset
    // processes don't outlive this controller.
    while (!holders_.empty()) {
        release(holders_.begin()->first);
    }
}

// Run a libgpiod tool to completion and report success. Optionally captures the
// tool's stdout into *out (used by read()). Uses fork + execvp so arguments are
// passed verbatim, never interpreted by a shell.
bool GpioController::runTool(const std::vector<std::string>& args, std::string* out) {
    int pipefd[2] = {-1, -1};
    if (out) {
        out->clear();
        if (pipe(pipefd) != 0) {
            std::cerr << "Error: pipe() failed: " << strerror(errno) << std::endl;
            return false;
        }
    }

    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "Error: fork() failed: " << strerror(errno) << std::endl;
        if (out) { close(pipefd[0]); close(pipefd[1]); }
        return false;
    }

    if (pid == 0) {
        // Child: redirect stdout to the pipe when capturing output.
        if (out) {
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);
        }

        // Build a NULL-terminated argv from the argument strings.
        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (const auto& a : args) {
            argv.push_back(const_cast<char*>(a.c_str()));
        }
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        // Only reached if exec failed.
        _exit(127);
    }

    // Parent: read the child's stdout (if requested), then reap it.
    if (out) {
        close(pipefd[1]);
        char buf[256];
        ssize_t n;
        while ((n = ::read(pipefd[0], buf, sizeof(buf))) > 0) {
            out->append(buf, static_cast<size_t>(n));
        }
        close(pipefd[0]);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        std::cerr << "Error: waitpid() failed: " << strerror(errno) << std::endl;
        return false;
    }

    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Fork + exec a long-running tool (a gpioset that holds a line) and return its
// pid WITHOUT waiting, so the caller can keep the line driven and later kill the
// process to release it. Returns -1 on failure.
pid_t GpioController::spawnHolder(const std::vector<std::string>& args) {
    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "Error: fork() failed: " << strerror(errno) << std::endl;
        return -1;
    }

    if (pid == 0) {
        // Child: become the process that holds the GPIO line. gpioset without a
        // -t period keeps the line driven until this process is killed.
        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (const auto& a : args) {
            argv.push_back(const_cast<char*>(a.c_str()));
        }
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        _exit(127);
    }

    return pid;
}

// Drive a line to a level and hold it by keeping a background gpioset alive.
// The holding pid is tracked per line so a later write()/release() can update or
// drop it.
bool GpioController::write(int line, GpioValue value) {
    // Drop any existing holder for this line so we can request it afresh at the
    // new level (libgpiod would otherwise report the line as busy).
    release(line);

    const std::string v = (value == GpioValue::HIGH) ? "1" : "0";

    // gpioset with no -t period drives the line and blocks, holding the level
    // until the process is killed:  gpioset -c <chip> <line>=<v>
    std::vector<std::string> args = {
        "gpioset",
        "-c", chip_,
        std::to_string(line) + "=" + v,
    };

    pid_t pid = spawnHolder(args);
    if (pid < 0) {
        std::cerr << "Error: could not start gpioset for " << chip_ << " line "
                  << line << std::endl;
        return false;
    }

    holders_[line] = pid;
    return true;
}

// Release a line previously driven with write() by terminating and reaping its
// background gpioset. No-op if the line is not currently held.
void GpioController::release(int line) {
    auto it = holders_.find(line);
    if (it == holders_.end()) {
        return;
    }

    // Terminate the background gpioset holding the line, then reap it so it
    // doesn't linger as a zombie. Killing it releases the line back to the
    // kernel.
    pid_t pid = it->second;
    kill(pid, SIGTERM);
    waitpid(pid, nullptr, 0);
    holders_.erase(it);
}

// Drive a line to a level for holdMs milliseconds, then release it. Runs a
// self-terminating gpioset (finite toggle sequence), producing a clean strobe
// such as an MCU reset pulse.
bool GpioController::pulse(int line, GpioValue value, int holdMs) {
    if (holdMs < 0) {
        holdMs = 0;
    }

    const std::string v = (value == GpioValue::HIGH) ? "1" : "0";

    // gpioset (libgpiod v2): drive <line>=<v>, hold for holdMs, then a final
    // period of 0 makes the tool toggle once more and exit — giving a clean,
    // finite pulse of `value` for holdMs before the line is released.
    //   gpioset -c <chip> -t <holdMs>ms,0 <line>=<v>
    std::vector<std::string> args = {
        "gpioset",
        "-c", chip_,
        "-t", std::to_string(holdMs) + "ms,0",
        std::to_string(line) + "=" + v,
    };

    if (!runTool(args, nullptr)) {
        std::cerr << "Error: gpioset failed for " << chip_ << " line " << line
                  << " (is the arduino user in the gpiod group?)" << std::endl;
        return false;
    }
    return true;
}

// Read the current level of a line via gpioget and parse its output.
bool GpioController::read(int line, GpioValue& value) {
    std::string output;

    // gpioget -c <chip> <line>  ->  e.g.  "38"=active
    std::vector<std::string> args = {
        "gpioget",
        "-c", chip_,
        std::to_string(line),
    };

    if (!runTool(args, &output)) {
        std::cerr << "Error: gpioget failed for " << chip_ << " line " << line
                  << std::endl;
        return false;
    }

    // gpioget prints the value as "<line>"=active / "<line>"=inactive. Match on
    // the text after '=' so the line number's own digits can't be misread.
    if (output.find("=inactive") != std::string::npos) {
        value = GpioValue::LOW;
        return true;
    }
    if (output.find("=active") != std::string::npos) {
        value = GpioValue::HIGH;
        return true;
    }

    std::cerr << "Error: could not parse gpioget output: " << output << std::endl;
    return false;
}
