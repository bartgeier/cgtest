/* test_cgtest_project.c - unit tests for cgtest_project_parse(), the
 * cgtest-project.json parser. Written in cgtest's own test convention
 * (void test_<name>(void)); see test_ctestscanner.c's header comment
 * for why main() below dispatches them manually instead of via a
 * generated cgtest-runner.
 */
#include "cgtest_project.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
#else
#include <unistd.h>
#define TEST_MKDIR(path) mkdir(path, 0755)
#define TEST_RMDIR(path) rmdir(path)
#endif

/* Windows' CRT remove() only ever deletes files - unlike POSIX, it
 * never falls back to rmdir() for a directory path, so a leftover
 * empty fixture directory from a prior test would otherwise survive
 * "teardown" and break the next test that expects a clean slate. */
static void test_remove_path(const char *path)
{
    if (remove(path) != 0) {
        TEST_RMDIR(path);
    }
}

static int test_failed = 0;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            test_failed = 1; \
            return; \
        } \
    } while (0)

#define FIXTURE_DIR "build/cgtest_project_fixture"
#define PROJECT_PATH FIXTURE_DIR "/cgtest-project.json"

static CGTestProject parse(const char *json)
{
    return cgtest_project_parse(json, strlen(json), "/base");
}

static void write_fixture_project(void)
{
    static const char *const json =
        "{\n"
        "    \"compiler_command\": \"gcc -std=c99 -O3\",\n"
        "    \"include_paths\": [\"src\"],\n"
        "    \"source_files\": [\"src/a.c\"],\n"
        "    \"output_path\": \"./build\",\n"
        "    \"test_directories\": [\"tests\"]\n"
        "}\n";
    FILE *f;

    TEST_MKDIR(FIXTURE_DIR);
    f = fopen(PROJECT_PATH, "wb");
    fputs(json, f);
    fclose(f);
}

static void remove_fixture_project(void)
{
    remove(PROJECT_PATH);
    test_remove_path(FIXTURE_DIR);
}

void test_parses_a_complete_project(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc -std=c99 -O3\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\", \"src/b.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(project.error == NULL);
    CHECK(strcmp(project.compiler_command, "gcc -std=c99 -O3") == 0);
    CHECK(project.include_paths.count == 1);
    CHECK(strcmp(project.include_paths.entries[0], "/base/src") == 0);
    CHECK(project.source_files.count == 2);
    CHECK(strcmp(project.source_files.entries[0], "/base/src/a.c") == 0);
    CHECK(strcmp(project.source_files.entries[1], "/base/src/b.c") == 0);
    CHECK(strcmp(project.output_path, "/base/build") == 0);
    CHECK(project.test_directories.count == 1);
    CHECK(strcmp(project.test_directories.entries[0], "/base/tests") == 0);

    cgtest_project_free(&project);
}

void test_msvc_defaults_to_false_when_absent(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc -std=c99 -O3\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(project.msvc == 0);

    cgtest_project_free(&project);
}

void test_msvc_can_be_set_true(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"cl /TC /W4\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"msvc\": true"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(project.msvc == 1);

    cgtest_project_free(&project);
}

void test_msvc_wrong_type_is_an_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"msvc\": \"yes\""
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "msvc") != NULL);

    cgtest_project_free(&project);
}

void test_single_translation_unit_defaults_to_false_when_absent(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc -std=c99 -O3\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(project.single_translation_unit == 0);

    cgtest_project_free(&project);
}

void test_single_translation_unit_can_be_set_true(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc -std=c99 -O3\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"single_translation_unit\": true"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(project.single_translation_unit == 1);

    cgtest_project_free(&project);
}

void test_single_translation_unit_wrong_type_is_an_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"single_translation_unit\": \"yes\""
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "single_translation_unit") != NULL);

    cgtest_project_free(&project);
}

void test_field_order_does_not_matter(void)
{
    const char *json =
        "{"
        "\"test_directories\": [\"tests\"],"
        "\"output_path\": \"./build\","
        "\"source_files\": [\"src/a.c\"],"
        "\"include_paths\": [\"src\"],"
        "\"compiler_command\": \"gcc\""
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(strcmp(project.compiler_command, "gcc") == 0);

    cgtest_project_free(&project);
}

void test_missing_field_is_reported_by_name(void)
{
    const char *json =
        "{"
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(project.error != NULL);
    CHECK(strstr(project.error, "compiler_command") != NULL);

    cgtest_project_free(&project);
}

void test_unknown_key_is_a_hard_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"includes_paths\": [\"typo\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "includes_paths") != NULL);

    cgtest_project_free(&project);
}

void test_duplicate_key_is_an_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"compiler_command\": \"clang\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "compiler_command") != NULL);

    cgtest_project_free(&project);
}

void test_wrong_type_for_string_field_is_an_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": [\"not\", \"a\", \"string\"],"
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "compiler_command") != NULL);

    cgtest_project_free(&project);
}

void test_wrong_type_for_array_element_is_an_error(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [\"src\", 42],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(!project.ok);
    CHECK(strstr(project.error, "include_paths") != NULL);

    cgtest_project_free(&project);
}

void test_invalid_json_is_an_error(void)
{
    CGTestProject project = parse("{ this is not json ");

    CHECK(!project.ok);
    CHECK(project.error != NULL);

    cgtest_project_free(&project);
}

void test_empty_json_is_an_error(void)
{
    CGTestProject project = parse("");

    CHECK(!project.ok);
    CHECK(project.error != NULL);

    cgtest_project_free(&project);
}

void test_non_object_top_level_is_an_error(void)
{
    CGTestProject project = parse("[\"just\", \"an\", \"array\"]");

    CHECK(!project.ok);
    CHECK(project.error != NULL);

    cgtest_project_free(&project);
}

void test_string_escapes_are_unescaped(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc \\\"quoted\\\"\","
        "\"include_paths\": [\"src\"],"
        "\"source_files\": [\"src/a.c\"],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    CGTestProject project = parse(json);

    CHECK(project.ok);
    CHECK(strcmp(project.compiler_command, "gcc \"quoted\"") == 0);

    cgtest_project_free(&project);
}

void test_free_on_failed_project_is_safe(void)
{
    CGTestProject project = parse("not json at all {{{");
    CHECK(!project.ok);
    cgtest_project_free(&project);
}

void test_load_accepts_the_project_file_directly(void)
{
    CGTestProject project;

    write_fixture_project();
    project = cgtest_project_load(PROJECT_PATH);

    CHECK(project.ok);
    CHECK(project.error == NULL);
    CHECK(strcmp(project.compiler_command, "gcc -std=c99 -O3") == 0);

    cgtest_project_free(&project);
    remove_fixture_project();
}

void test_load_accepts_the_containing_directory(void)
{
    CGTestProject project;

    write_fixture_project();
    project = cgtest_project_load(FIXTURE_DIR);

    CHECK(project.ok);
    CHECK(project.error == NULL);
    CHECK(strcmp(project.compiler_command, "gcc -std=c99 -O3") == 0);
    CHECK(project.include_paths.count == 1);
    CHECK(strstr(project.include_paths.entries[0], "/" FIXTURE_DIR "/src") != NULL);

    cgtest_project_free(&project);
    remove_fixture_project();
}

void test_load_missing_project_in_existing_directory_is_an_error(void)
{
    CGTestProject project;

    TEST_MKDIR(FIXTURE_DIR);
    project = cgtest_project_load(FIXTURE_DIR);

    CHECK(!project.ok);
    CHECK(project.error != NULL);
    CHECK(strstr(project.error, "cgtest-project.json not found") != NULL);

    cgtest_project_free(&project);
    test_remove_path(FIXTURE_DIR);
}

void test_scan_optional_fields_reports_both_present(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"msvc\": true,"
        "\"single_translation_unit\": true"
        "}";
    int has_msvc = 0;
    int has_stu = 0;

    CHECK(cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
    CHECK(has_msvc);
    CHECK(has_stu);
}

void test_scan_optional_fields_reports_both_absent(void)
{
    /* The exact shape of a cgtest-project.json written before "msvc"
     * (let alone "single_translation_unit") existed - see
     * cgtest_create_patch_missing_optional_fields() (cgtest_create.c),
     * which relies on this to know what to patch in. */
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"]"
        "}";
    int has_msvc = 1;
    int has_stu = 1;

    CHECK(cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
    CHECK(!has_msvc);
    CHECK(!has_stu);
}

void test_scan_optional_fields_reports_only_msvc_present(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\"tests\"],"
        "\"msvc\": false"
        "}";
    int has_msvc = 0;
    int has_stu = 1;

    CHECK(cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
    CHECK(has_msvc);
    CHECK(!has_stu);
}

void test_scan_optional_fields_rejects_invalid_json(void)
{
    /* The exact bug found earlier: a missing comma between array
     * elements - cgtest's own jsmn-based parser tolerates it (which is
     * how it slipped in unnoticed), but this function must not, since
     * it's the one deciding whether cgtest_create_run() is safe to
     * patch a field into the file at all. */
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\".\" \"tests\"]"
        "}";
    int has_msvc = 1;
    int has_stu = 1;

    CHECK(!cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
}

void test_scan_optional_fields_rejects_unknown_key(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"bogus_field\": true"
        "}";
    int has_msvc = 1;
    int has_stu = 1;

    CHECK(!cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
}

void test_scan_optional_fields_rejects_non_object_top_level(void)
{
    const char *json = "[1, 2, 3]";
    int has_msvc = 1;
    int has_stu = 1;

    CHECK(!cgtest_project_scan_optional_fields(json, strlen(json), &has_msvc, &has_stu));
}

void test_parse_valid_json_has_no_bad_separators(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\".\"]"
        "}";
    CGTestProject project = cgtest_project_parse(json, strlen(json), "/base");

    CHECK(project.ok);
    CHECK(!project.bad_separators);

    cgtest_project_free(&project);
}

void test_parse_flags_trailing_comma_after_last_field(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\".\"],"
        "}";
    CGTestProject project = cgtest_project_parse(json, strlen(json), "/base");

    CHECK(project.ok);
    CHECK(project.bad_separators);

    cgtest_project_free(&project);
}

void test_parse_flags_trailing_comma_in_array(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\".\",]"
        "}";
    CGTestProject project = cgtest_project_parse(json, strlen(json), "/base");

    CHECK(project.ok);
    CHECK(project.bad_separators);

    cgtest_project_free(&project);
}

void test_parse_flags_missing_comma_in_array(void)
{
    const char *json =
        "{"
        "\"compiler_command\": \"gcc\","
        "\"include_paths\": [],"
        "\"source_files\": [],"
        "\"output_path\": \"./build\","
        "\"test_directories\": [\".\" \"tests\"]"
        "}";
    CGTestProject project = cgtest_project_parse(json, strlen(json), "/base");

    CHECK(project.ok);
    CHECK(project.bad_separators);

    cgtest_project_free(&project);
}

typedef struct {
    const char *name;
    void (*fn)(void);
} TestCase;

int main(void)
{
    static const TestCase cases[] = {
        { "test_parses_a_complete_project", test_parses_a_complete_project },
        { "test_msvc_defaults_to_false_when_absent", test_msvc_defaults_to_false_when_absent },
        { "test_msvc_can_be_set_true", test_msvc_can_be_set_true },
        { "test_msvc_wrong_type_is_an_error", test_msvc_wrong_type_is_an_error },
        { "test_single_translation_unit_defaults_to_false_when_absent", test_single_translation_unit_defaults_to_false_when_absent },
        { "test_single_translation_unit_can_be_set_true", test_single_translation_unit_can_be_set_true },
        { "test_single_translation_unit_wrong_type_is_an_error", test_single_translation_unit_wrong_type_is_an_error },
        { "test_field_order_does_not_matter", test_field_order_does_not_matter },
        { "test_missing_field_is_reported_by_name", test_missing_field_is_reported_by_name },
        { "test_unknown_key_is_a_hard_error", test_unknown_key_is_a_hard_error },
        { "test_duplicate_key_is_an_error", test_duplicate_key_is_an_error },
        { "test_wrong_type_for_string_field_is_an_error", test_wrong_type_for_string_field_is_an_error },
        { "test_wrong_type_for_array_element_is_an_error", test_wrong_type_for_array_element_is_an_error },
        { "test_invalid_json_is_an_error", test_invalid_json_is_an_error },
        { "test_empty_json_is_an_error", test_empty_json_is_an_error },
        { "test_non_object_top_level_is_an_error", test_non_object_top_level_is_an_error },
        { "test_string_escapes_are_unescaped", test_string_escapes_are_unescaped },
        { "test_free_on_failed_project_is_safe", test_free_on_failed_project_is_safe },
        { "test_load_accepts_the_project_file_directly", test_load_accepts_the_project_file_directly },
        { "test_load_accepts_the_containing_directory", test_load_accepts_the_containing_directory },
        { "test_load_missing_project_in_existing_directory_is_an_error", test_load_missing_project_in_existing_directory_is_an_error },
        { "test_scan_optional_fields_reports_both_present", test_scan_optional_fields_reports_both_present },
        { "test_scan_optional_fields_reports_both_absent", test_scan_optional_fields_reports_both_absent },
        { "test_scan_optional_fields_reports_only_msvc_present", test_scan_optional_fields_reports_only_msvc_present },
        { "test_scan_optional_fields_rejects_invalid_json", test_scan_optional_fields_rejects_invalid_json },
        { "test_scan_optional_fields_rejects_unknown_key", test_scan_optional_fields_rejects_unknown_key },
        { "test_scan_optional_fields_rejects_non_object_top_level", test_scan_optional_fields_rejects_non_object_top_level },
        { "test_parse_valid_json_has_no_bad_separators", test_parse_valid_json_has_no_bad_separators },
        { "test_parse_flags_trailing_comma_after_last_field", test_parse_flags_trailing_comma_after_last_field },
        { "test_parse_flags_trailing_comma_in_array", test_parse_flags_trailing_comma_in_array },
        { "test_parse_flags_missing_comma_in_array", test_parse_flags_missing_comma_in_array }
    };
    size_t count = sizeof(cases) / sizeof(cases[0]);
    size_t i;
    size_t failed = 0;

    for (i = 0; i < count; i++) {
        test_failed = 0;
        cases[i].fn();
        printf("[%s] %s\n", test_failed ? "FAIL" : "PASS", cases[i].name);
        if (test_failed) {
            failed++;
        }
    }

    printf("\n%lu/%lu passed\n", (unsigned long)(count - failed), (unsigned long)count);
    return failed == 0 ? 0 : 1;
}
