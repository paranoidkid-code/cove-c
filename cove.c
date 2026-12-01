
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdlib.h>

const char *POSTFIX = ".cove";

/**
 * @brief Checks whether the filename ends with the postfix
 * 
 * @param filename The file's full name you want to check
 * @param postfix The postfix you want to check
 * @param new_filename A pointer to a buffer 
 * that will contain the new filename without the postfix
 * 
 * @return Whether the filename ends with the postfix (true / false)
 */
bool endswith(const char *filename, const char *postfix, char* new_filename) {
    if (!filename || !postfix) return false;

    // get lengths of strings
    size_t filename_len = strlen(filename);
    size_t postfix_len = strlen(postfix);
    
    // if the postfix is longer that the filename its not in it
    if (postfix_len > filename_len) return false;

    // point start to the start of the postfix
    const char *start = filename + filename_len - postfix_len;

    // loop until see that its not the same
    for (size_t i = 0; i < postfix_len; i++) {
        if (tolower((unsigned char)start[i]) != tolower((unsigned char)postfix[i])) {
            return false;
        }
    }

    size_t no_ext_len = filename_len - postfix_len;
    size_t i;
    for (i = 0; i < no_ext_len; i++) {
        new_filename[i] = filename[i];
    }
    // new_filename[i] = '.';
    // new_filename[i + 1] = 'c';
    // new_filename[i + 2] = '\0';
    new_filename[i] = '\0';

    return true;
}
/**
 * @brief Gets the file size from a file
 * 
 * @param in_file The opened file (using "rb")
 * @return The file size in bytes
 */
long get_file_size(FILE *in_file) {
    // move the file pointer to the end
    if (fseek(in_file, 0, SEEK_END) != 0) {
        return -1;
    }

    // get the current byte offset
    long size = ftell(in_file);

    // reset the file cursor
    rewind(in_file);

    return size;
}

int compile_gcc(const char *out_filename) {
    // get string length
    int buffer_len = 2 * strlen(out_filename) + strlen("gcc -O3 .c -o ") + 1;
    char buffer[buffer_len];
    
    // put string into buffer
    snprintf(buffer, sizeof(buffer), "gcc -O3 %s.c -o %s", out_filename, out_filename);

    // run gcc compile command
    int status = system(buffer);

    // check if the terminal failed to execute
    if (status == -1) {
        perror("Failed to execute shell");
        return 1;
    } // check if gcc failed to execute
    else if (status != 0) {
        printf("Compilation failed with code %d\n", status);
        return 1;
    }

    printf("Compilation successful");
    return 0;
}

void write_c(FILE *out_file, char *contents) {
    // for now hardcode 'printf("hello world");'
    fprintf(out_file, "#include <stdio.h>\nint main() {\nprintf(\"hello world\");\n}");
}

int process_file(const char *in_filename, const char *out_filename) {
    // TODO: need 5 things:

    // 1) ---- open the files ----

    // open the input file
    FILE *in_file = fopen(in_filename, "rb");
    if (in_file == NULL) {
        perror("Error opening file");
        return 1;
    }
    
    // create the output C file
    char c_out_filename[strlen(out_filename) + 3];
    sprintf(c_out_filename, "%s.c", out_filename);
    FILE *out_file = fopen(c_out_filename, "w");
    if (out_file == NULL) {
        fclose(in_file);
        perror("Error creating C file");
        return 1;
    }

    // 2) ---- read input file ----

    // get length
    long file_len = get_file_size(in_file);
    if (file_len == -1) {
        perror("Error fseek failed");
        fclose(in_file);
        fclose(out_file);
        return 1;
    }

    // read input file
    char *contents = (char *)malloc(file_len + 1);
    if (contents == NULL) {
        perror("Error malloc failed");
        fclose(in_file);
        fclose(out_file);
        return 1;
    }

    size_t bytes_read = fread(contents, 1, file_len, in_file);
    if (bytes_read < (size_t)file_len) {
        if (ferror(in_file)) {
            perror("Error reading file received");
            fclose(in_file);
            fclose(out_file);
            free(contents);
            return 1;
        }
    }
    contents[bytes_read] = '\0';

    // print the in file just in case
    printf("File contents:\n%s\n", contents);
    
    // 3) ---- rewrite it in C to the output file ----
    write_c(out_file, contents);

    // 4) ---- cleanup ----
    fclose(in_file);
    fclose(out_file);
    free(contents);

    // 5) ---- compile ----
    compile_gcc(out_filename);
    return 0;
}

int main(int argc, char const *argv[]) {
    // if there are more or less than 2 args (cove filename.cove), display error msg and return
    if (argc != 2) {
        fprintf(stderr, "Unexpected amount of args, 1 needed\nUsage: cove filename.cove\n");
        return 1;
    }

    const char *filename = argv[1];
    char new_filename[strlen(filename) + 1];

    // if the filename doesnt end with the needed postfix, display error msg and return
    if (!endswith(filename, POSTFIX, new_filename)) {
        fprintf(stderr, "Filename %s's postfix is unrecognized\nExpected: %s\n", filename, POSTFIX);
        return 1;
    }

    int exit_code = process_file(filename, new_filename);

    return exit_code;
}
