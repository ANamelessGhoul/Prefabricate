CC=${CC:=gcc}

$CC -g src/main.c src/stringlib.c -o generator -std=c11 -pedantic -Wall