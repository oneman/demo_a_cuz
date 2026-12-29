/* Read console commands on stdin, print what the XCB program's console prints. */
#include "../xcb/core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void flush(int print) { for (int i = 0; i < R.nline; i++) { if (print) puts(R.line[i]); free(R.line[i]); } R.nline = 0; }
int main(void) {
    char line[256]; rig_init(); flush(0);
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        if (line[strspn(line, " \t")]) { rig_exec(line); flush(1); }
    }
    return 0;
}
