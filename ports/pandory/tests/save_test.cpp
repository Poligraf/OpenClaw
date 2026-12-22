// The background save: the file is complete after SaveFlush, a later save wins, and nothing is left over.
// Run by save_test.sh.
#include "pandory.h"
#include <assert.h>
#include <stdio.h>
#include <string>
#include <unistd.h>

static std::string Read(const std::string& path)
{
    std::string s;
    if (FILE* f = fopen(path.c_str(), "r")) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
        fclose(f);
    }
    return s;
}

int main()
{
    const std::string path = "save_test.xml", big(200000, 'a');
    pdx::SaveInBackground(path, big);
    pdx::SaveFlush();
    assert(Read(path) == big);
    pdx::SaveInBackground(path, big);
    pdx::SaveInBackground(path, "<second/>");  // waits for the first
    pdx::SaveFlush();
    assert(Read(path) == "<second/>");
    assert(access((path + ".tmp").c_str(), F_OK) != 0);
    pdx::SaveInBackground("no-such-folder/x.xml", "x");  // reports, does not crash
    pdx::SaveFlush();
    unlink(path.c_str());
    puts("save_test: all passed");
    return 0;
}
