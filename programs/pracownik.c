#include <stdio.h>
#include "config.h"
#include "logger.h"
#include "ipc_utils.h"
#include "error_handler.h"

int main(int argc, char *argv[]) {
    int arg = -1;
    if (argc > 1) arg = parse_arg(argv[1], "arg pracownika");
    IPCContext ctx = ipc_attach();
    log_event(ROLE_PRACOWNIK, "Pracownik S%d gotowy", arg);
    ipc_detach(&ctx);
    return 0;
}
