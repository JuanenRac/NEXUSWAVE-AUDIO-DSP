// NEXUSWAVE-AUDIO-DSP - host tests of the TCP inputs when the program already holds many files: a socket that select()
// cannot watch is refused, never put into the set.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <fcntl.h>
#include <sys/resource.h>

#include <mutex>
#include <string>
#include <vector>

#include "check.hpp"
#include "rds_sockets.hpp"

using namespace nexuswave::dsp;

int main() {
    const RdsParseResult read =
        rds_parse("nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\nradiotext=Radio de Yecla\npty=10\nuecp=1\nuecp_port=45401\n");
    CHECK(read.ok);
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsLive live(scheduler);
    CHECK(live.apply(read.config).empty());
    std::mutex guard;
    RdsInputServer server("127.0.0.1");

    rlimit limit{};
    CHECK(getrlimit(RLIMIT_NOFILE, &limit) == 0);
    const rlim_t wanted = FD_SETSIZE + 64;
    if (limit.rlim_max != RLIM_INFINITY && limit.rlim_max < wanted) {
        return check_result();  // this computer cannot open that many files
    }
    limit.rlim_cur = wanted;
    CHECK(setrlimit(RLIMIT_NOFILE, &limit) == 0);
    std::vector<int> held;
    for (int fd = 0; fd >= 0 && fd < FD_SETSIZE;) {
        fd = open("/dev/null", O_RDONLY);
        if (fd >= 0) held.push_back(fd);
    }
    CHECK(!held.empty() && held.back() >= FD_SETSIZE - 1);
    server.poll(live, guard, 0);
    CHECK(server.uecp_port() == 0);

    for (const int fd : held) ::close(fd);
    server.poll(live, guard, 0);
    CHECK(server.uecp_port() == 45401);
    return check_result();
}
