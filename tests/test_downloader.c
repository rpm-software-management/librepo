#define _GNU_SOURCE
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "librepo/librepo.h"
#include "librepo/rcodes.h"
#include "librepo/util.h"
#include "librepo/downloader.h"
#include "librepo/handle_internal.h"
#include "librepo/xattr_internal.h"

#include "fixtures.h"
#include "testsys.h"
#include "test_url_substitution.h"

START_TEST(test_downloader_no_list)
{
    GError *err = NULL;
    ck_assert(lr_download(NULL, FALSE, &err));
    ck_assert_ptr_null(err);
}
END_TEST

START_TEST(test_downloader_single_file)
{
    LrHandle *handle;
    GSList *list = NULL;
    GError *err = NULL;
    int fd1;
    char *tmpfn1;
    LrDownloadTarget *t1;
    GError *tmp_err = NULL;

    // Prepare handle

    handle = lr_handle_init();
    ck_assert_ptr_nonnull(handle);

    char *urls[] = {"http://www.google.com", NULL};
    ck_assert(lr_handle_setopt(handle, NULL, LRO_URLS, urls));
    lr_handle_prepare_internal_mirrorlist(handle, FALSE, &tmp_err);
    ck_assert_ptr_null(tmp_err);


    // Prepare list of download targets

    tmpfn1 = lr_pathconcat(test_globals.tmpdir, "single_file_XXXXXX", NULL);

    fd1 = mkstemp(tmpfn1);
    g_free(tmpfn1);
    ck_assert_int_ge(fd1, 0);

    t1 = lr_downloadtarget_new(handle, "index.html", NULL, fd1, NULL, NULL,
                               0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL,
                               FALSE, FALSE);
    ck_assert_ptr_nonnull(t1);

    list = g_slist_append(list, t1);

    // Download

    ck_assert(lr_download(list, FALSE, &err));
    ck_assert_ptr_null(err);

    lr_handle_free(handle);

    // Check results

    for (GSList *elem = list; elem; elem = g_slist_next(elem)) {
            LrDownloadTarget *dtarget = elem->data;
            if (dtarget->err) {
                printf("Error msg: %s\n", dtarget->err);
                ck_abort();
            }
    }

    g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    close(fd1);
}
END_TEST

START_TEST(test_downloader_single_file_2)
{
    GSList *list = NULL;
    GError *err = NULL;
    int fd1;
    char *tmpfn1;
    LrDownloadTarget *t1;

    // Prepare list of download targets

    tmpfn1 = lr_pathconcat(test_globals.tmpdir, "single_file_2_XXXXXX", NULL);

    fd1 = mkstemp(tmpfn1);
    g_free(tmpfn1);
    ck_assert_int_ge(fd1, 0);

    t1 = lr_downloadtarget_new(NULL, "http://seznam.cz/index.html", NULL,
                               fd1, NULL, NULL, 0, 0, NULL, NULL, NULL,
                               NULL, NULL, 0, 0, NULL, FALSE, FALSE);
    ck_assert_ptr_nonnull(t1);

    list = g_slist_append(list, t1);

    // Download

    ck_assert(lr_download(list, FALSE, &err));
    ck_assert_ptr_null(err);

    // Check results

    for (GSList *elem = list; elem; elem = g_slist_next(elem)) {
            LrDownloadTarget *dtarget = elem->data;
            if (dtarget->err) {
                printf("Error msg: %s\n", dtarget->err);
                ck_abort();
            }
    }

    g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    close(fd1);
}
END_TEST

START_TEST(test_downloader_two_files)
{
    LrHandle *handle;
    GSList *list = NULL;
    GError *err = NULL;
    int fd1, fd2;
    char *tmpfn1, *tmpfn2;
    LrDownloadTarget *t1, *t2;
    GError *tmp_err = NULL;

    // Prepare handle

    handle = lr_handle_init();
    ck_assert_ptr_nonnull(handle);

    char *urls[] = {"http://www.google.com", NULL};
    ck_assert(lr_handle_setopt(handle, NULL, LRO_URLS, urls));
    lr_handle_prepare_internal_mirrorlist(handle, FALSE, &tmp_err);
    ck_assert_ptr_null(tmp_err);

    // Prepare list of download targets

    tmpfn1 = lr_pathconcat(test_globals.tmpdir, "single_file_1_XXXXXX", NULL);
    tmpfn2 = lr_pathconcat(test_globals.tmpdir, "single_file_2_XXXXXX", NULL);

    fd1 = mkstemp(tmpfn1);
    fd2 = mkstemp(tmpfn2);
    g_free(tmpfn1);
    g_free(tmpfn2);
    ck_assert_int_ge(fd1, 0);
    ck_assert_int_ge(fd2, 0);

    t1 = lr_downloadtarget_new(handle, "index.html", NULL, fd1, NULL,
                               NULL, 0, 0, NULL, NULL, NULL,
                               NULL, NULL, 0, 0, NULL, FALSE, FALSE);
    ck_assert_ptr_nonnull(t1);
    t2 = lr_downloadtarget_new(handle, "index.html", "http://seznam.cz", fd2,
                               NULL, NULL, 0, 0, NULL, NULL, NULL,
                               NULL, NULL, 0, 0, NULL, FALSE, FALSE);
    ck_assert_ptr_nonnull(t2);

    list = g_slist_append(list, t1);
    list = g_slist_append(list, t2);

    // Download

    ck_assert(lr_download(list, FALSE, &err));
    ck_assert_ptr_null(err);

    lr_handle_free(handle);

    // Check results

    for (GSList *elem = list; elem; elem = g_slist_next(elem)) {
            LrDownloadTarget *dtarget = elem->data;
            if (dtarget->err) {
                printf("Error msg: %s\n", dtarget->err);
                ck_abort();
            }
    }

    g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    close(fd1);
    close(fd2);
}
END_TEST

START_TEST(test_downloader_three_files_with_error)
{
    LrHandle *handle;
    GSList *list = NULL;
    GError *err = NULL;
    int fd1, fd2, fd3;
    char *tmpfn1, *tmpfn2, *tmpfn3;
    LrDownloadTarget *t1, *t2, *t3;
    GError *tmp_err = NULL;

    // Prepare handle

    handle = lr_handle_init();
    ck_assert_ptr_nonnull(handle);

    char *urls[] = {"http://www.google.com", NULL};
    ck_assert(lr_handle_setopt(handle, NULL, LRO_URLS, urls));
    lr_handle_prepare_internal_mirrorlist(handle, FALSE, &tmp_err);
    ck_assert_ptr_null(tmp_err);

    // Prepare list of download targets

    tmpfn1 = lr_pathconcat(test_globals.tmpdir, "single_file_1_XXXXXX", NULL);
    tmpfn2 = lr_pathconcat(test_globals.tmpdir, "single_file_2_XXXXXX", NULL);
    tmpfn3 = lr_pathconcat(test_globals.tmpdir, "single_file_3_XXXXXX", NULL);

    fd1 = mkstemp(tmpfn1);
    fd2 = mkstemp(tmpfn2);
    fd3 = mkstemp(tmpfn3);
    g_free(tmpfn1);
    g_free(tmpfn2);
    g_free(tmpfn3);
    ck_assert_int_ge(fd1, 0);
    ck_assert_int_ge(fd2, 0);
    ck_assert_int_ge(fd3, 0);

    t1 = lr_downloadtarget_new(handle, "index.html", NULL, fd1, NULL, NULL,
                               0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL,
                               FALSE, FALSE);
    ck_assert_ptr_nonnull(t1);

    t2 = lr_downloadtarget_new(handle, "index.html", "http://seznam.cz", fd2,
                               NULL, NULL, 0, 0, NULL, NULL, NULL, NULL,
                               NULL, 0, 0, NULL, FALSE, FALSE);
    ck_assert_ptr_nonnull(t2);

    t3 = lr_downloadtarget_new(handle, "i_hope_this_page_doesnt_exists.html",
                               "http://google.com", fd3, NULL, NULL,
                               0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL,
                               FALSE, FALSE);
    ck_assert_ptr_nonnull(t3);

    list = g_slist_append(list, t1);
    list = g_slist_append(list, t2);
    list = g_slist_append(list, t3);

    // Download

    ck_assert(lr_download(list, FALSE, &err));
    ck_assert_ptr_null(err);

    lr_handle_free(handle);

    // Check results

    int x = 0;
    for (GSList *elem = list; elem; elem = g_slist_next(elem)) {
            LrDownloadTarget *dtarget = elem->data;
            ++x;

            if (x != 3 && dtarget->err) {
                printf("Error msg: %s\n", dtarget->err);
                ck_abort();
            }

            if (x == 3 && !dtarget->err) {
                printf("No 404 error raised!\n");
                ck_abort();
            }
    }

    g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    close(fd1);
    close(fd2);
    close(fd3);
}
END_TEST

START_TEST(test_downloader_checksum)
{
    const struct {
        const char *sha512;
        int expect_err;
    } tests[] = {
        {
            "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e",
            0,
        },
        {
            "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
            1,
        },
        {
            NULL
        }
    };
    int i;

    for (i = 0; tests[i].sha512; i++) {
        LrHandle *handle;
        GSList *list = NULL;
        GError *err = NULL;
        int fd1;
        char *tmpfn1;
        LrDownloadTargetChecksum *checksum;
        GSList *checksums = NULL;
        LrDownloadTarget *t1;
        GError *tmp_err = NULL;

        // Prepare handle

        handle = lr_handle_init();
        ck_assert_ptr_nonnull(handle);

        char *urls[] = {"file:///", NULL};
        ck_assert(lr_handle_setopt(handle, NULL, LRO_URLS, urls));
        lr_handle_prepare_internal_mirrorlist(handle, FALSE, &tmp_err);
        ck_assert_ptr_null(tmp_err);


        // Prepare list of download targets

        tmpfn1 = lr_pathconcat(test_globals.tmpdir, "single_file_XXXXXX", NULL);

        fd1 = mkstemp(tmpfn1);
        g_free(tmpfn1);
        ck_assert_int_ge(fd1, 0);

        checksum = lr_downloadtargetchecksum_new(LR_CHECKSUM_SHA512,
                                                 tests[i].sha512);
        checksums = g_slist_append(checksums, checksum);

        t1 = lr_downloadtarget_new(handle, "dev/null", NULL, fd1, NULL, checksums,
                                   0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL,
                                   FALSE, FALSE);
        ck_assert_ptr_nonnull(t1);

        list = g_slist_append(list, t1);

        // Download

        ck_assert(lr_download(list, FALSE, &err));
        ck_assert_ptr_null(err);

        lr_handle_free(handle);

        // Check results

        for (GSList *elem = list; elem; elem = g_slist_next(elem)) {
                LrDownloadTarget *dtarget = elem->data;
                if (!tests[i].expect_err) {
                    if (dtarget->err) {
                        printf("Error msg: %s\n", dtarget->err);
                        ck_abort();
                    }
                } else {
                    if (!dtarget->err) {
                        printf("No checksum error raised!\n");
                        ck_abort();
                    }
                }
        }

        g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
        close(fd1);
    }
}
END_TEST

/* Answer every connection with the response until killed */
static void
http_server(int sock, const char *response)
{
    for (;;) {
        char buf[4096];
        int conn = accept(sock, NULL, NULL);
        if (conn < 0)
            continue;
        ssize_t r = read(conn, buf, sizeof(buf));  // The request is ignored
        r = write(conn, response, strlen(response));
        (void) r;
        close(conn);
    }
}

/* Header names are case-insensitive (HTTP/2 servers send them in lower
 * case) and there doesn't have to be a space after the colon. Such
 * Content-Length must be compared with the expected size too. */
START_TEST(test_downloader_content_length_header)
{
    const char *response = "HTTP/1.1 200 OK\r\n"
                           "content-length:11\r\n"
                           "Connection: close\r\n"
                           "\r\n"
                           "hello world";
    const gint64 expected_sizes[] = {1000, 11};  // A wrong and the right size
    struct sockaddr_in addr = {0};
    socklen_t addr_len = sizeof(addr);

    // Listen on a free port of the loopback interface
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    ck_assert_int_eq(bind(sock, (struct sockaddr *) &addr, sizeof(addr)), 0);
    ck_assert_int_eq(listen(sock, 8), 0);
    ck_assert_int_eq(getsockname(sock, (struct sockaddr *) &addr, &addr_len), 0);

    pid_t server = fork();
    ck_assert_int_ge(server, 0);
    if (server == 0)
        http_server(sock, response);
    close(sock);

    // No proxy for the local transfer
    LrHandle *handle = lr_handle_init();
    ck_assert_ptr_nonnull(handle);
    ck_assert(lr_handle_setopt(handle, NULL, LRO_PROXY, ""));

    gchar *url = g_strdup_printf("http://127.0.0.1:%d/file", ntohs(addr.sin_port));
    char *fn = lr_pathconcat(test_globals.tmpdir, "content_length_header", NULL);
    for (int i = 0; i < 2; i++) {
        GError *err = NULL;
        LrDownloadTarget *t = lr_downloadtarget_new(handle, url, NULL, -1, fn, NULL,
                                                    expected_sizes[i], FALSE,
                                                    NULL, NULL, NULL, NULL, NULL,
                                                    0, 0, NULL, FALSE, FALSE);
        GSList *list = g_slist_append(NULL, t);
        ck_assert(lr_download(list, FALSE, &err));
        ck_assert_ptr_null(err);
        if (expected_sizes[i] != 11)
            ck_assert_msg(t->err && strstr(t->err, "Inconsistent server data"),
                          "Size mismatch not detected: %s",
                          t->err ? t->err : "(no error)");
        else
            ck_assert_msg(t->err == NULL, "Unexpected error: %s", t->err);
        g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    }

    // SIGKILL: the server inherited check's SIGTERM handler, which would
    // forward the signal to the whole process group
    kill(server, SIGKILL);
    waitpid(server, NULL, 0);
    lr_handle_free(handle);
    lr_free(fn);
    g_free(url);
}
END_TEST

#define STREAM_CONTENT      "foo\nbar\n\n"
#define STREAM_MD5          "8b03476e0c92a803ed47e0817b2717ed"
#define STREAM_MD5_WRONG    "00000000000000000000000000000000"
#define STREAM_SHA256       "242218bd1466c1ab22e501d1e86bc906bacfd6943ded790ea8b2b040e618d81b"
#define STREAM_SHA256_WRONG "0000000000000000000000000000000000000000000000000000000000000000"
#define STREAM_SRC_NAME     "checksum_streaming_src"

/* Create file fn with the first len bytes of STREAM_CONTENT followed by
 * extra. If in_progress, mark it as being downloaded by librepo, so that
 * the download can be resumed. */
static void
write_streaming_file(const char *fn, size_t len, const char *extra,
                     gboolean in_progress)
{
    int fd = open(fn, O_CREAT | O_TRUNC | O_WRONLY, 0666);
    ck_assert_int_ge(fd, 0);
    ck_assert_int_eq(write(fd, STREAM_CONTENT, len), len);
    ck_assert_int_eq(write(fd, extra, strlen(extra)), strlen(extra));
    if (in_progress
        && FSETXATTR(fd, "user.librepo.downloadinprogress", "1", 1, 0) == -1)
        ck_assert_msg(errno == ENOTSUP, "FSETXATTR failed: %s",
                      g_strerror(errno));
    close(fd);
}

/* Keep the message of the mirror failure */
static int
streaming_mirror_failure(void *clientp, const char *msg,
                         G_GNUC_UNUSED const char *url)
{
    gchar **failure = clientp;
    g_free(*failure);
    *failure = g_strdup(msg);
    return LR_CB_OK;
}

/* Download STREAM_CONTENT into the file name in the temporary directory
 * with the given checksums (NULL to omit one, verified in this order).
 * The file may already exist. err_part is a part of the expected error
 * message or NULL if the download must succeed. */
static void
run_streaming_checksum_case(const char *name,
                            const char *md5,
                            const char *sha256,
                            gboolean resume,
                            const char *err_part)
{
    LrHandle *handle = lr_handle_init();
    GSList *checksums = NULL;
    GSList *list = NULL;
    LrDownloadTarget *target;
    GError *err = NULL;
    char *urls[] = {NULL, NULL};
    char *dst = lr_pathconcat(test_globals.tmpdir, name, NULL);
    gchar *failure = NULL;
    char buf[256];
    ssize_t len;
    int fd;

    urls[0] = g_strdup_printf("file://%s/", test_globals.tmpdir);
    ck_assert(lr_handle_setopt(handle, NULL, LRO_URLS, urls));
    lr_handle_prepare_internal_mirrorlist(handle, FALSE, &err);
    ck_assert_ptr_null(err);

    if (md5)
        checksums = g_slist_append(checksums,
            lr_downloadtargetchecksum_new(LR_CHECKSUM_MD5, md5));
    if (sha256)
        checksums = g_slist_append(checksums,
            lr_downloadtargetchecksum_new(LR_CHECKSUM_SHA256, sha256));

    fd = open(dst, O_CREAT | O_RDWR, 0666);
    ck_assert_int_ge(fd, 0);
    target = lr_downloadtarget_new(handle, STREAM_SRC_NAME, NULL, fd, NULL,
                                   checksums, 0, resume, NULL, &failure, NULL,
                                   streaming_mirror_failure, NULL, 0, 0, NULL,
                                   FALSE, FALSE);
    list = g_slist_append(list, target);
    ck_assert(lr_download(list, FALSE, &err));
    ck_assert_ptr_null(err);

    if (err_part) {
        ck_assert_msg(target->err, "%s: Download didn't fail", name);
        ck_assert_msg(failure && strstr(failure, err_part),
                      "%s: Expected error \"%s\", got: %s",
                      name, err_part, failure);
    } else {
        ck_assert_msg(!target->err, "%s: Unexpected error: %s",
                      name, target->err);
        len = pread(fd, buf, sizeof(buf), 0);
        ck_assert_msg(len == (ssize_t) strlen(STREAM_CONTENT)
                      && !memcmp(buf, STREAM_CONTENT, len),
                      "%s: Unexpected file content", name);
    }

    g_slist_free_full(list, (GDestroyNotify) lr_downloadtarget_free);
    close(fd);
    lr_handle_free(handle);
    g_free(urls[0]);
    g_free(dst);
    g_free(failure);
}

/* The checksum is calculated from the received data, except where that
 * isn't the whole file. */
START_TEST(test_downloader_checksum_streaming)
{
    char *fn;
    char buf[256];
    ssize_t len;

    fn = lr_pathconcat(test_globals.tmpdir, STREAM_SRC_NAME, NULL);
    write_streaming_file(fn, strlen(STREAM_CONTENT), "", FALSE);
    g_free(fn);

    // A matching checksum is cached in the extended attributes
    run_streaming_checksum_case("checksum_streaming_1", NULL, STREAM_SHA256,
                                FALSE, NULL);
    fn = lr_pathconcat(test_globals.tmpdir, "checksum_streaming_1", NULL);
    len = GETXATTR(fn, XATTR_CHKSUM_PREFIX "sha256", buf, sizeof(buf)-1);
    if (len >= 0) {
        buf[len] = 0;
        ck_assert_str_eq(buf, STREAM_SHA256);
    } else {
        ck_assert_msg(errno == ENOTSUP, "Reading the cached checksum failed: %s",
                      g_strerror(errno));
    }
    g_free(fn);

    // Only the first checksum is calculated from the received data, the
    // second one by reading the file
    run_streaming_checksum_case("checksum_streaming_2", STREAM_MD5_WRONG,
                                STREAM_SHA256, FALSE, NULL);
    run_streaming_checksum_case("checksum_streaming_3", STREAM_MD5_WRONG,
                                STREAM_SHA256_WRONG, FALSE,
                                "Calculated: " STREAM_MD5 "(md5) "
                                STREAM_SHA256 "(sha256)  Expected: "
                                STREAM_MD5_WRONG "(md5) "
                                STREAM_SHA256_WRONG "(sha256) ");

    // The already downloaded part of a resumed file is calculated first
    fn = lr_pathconcat(test_globals.tmpdir, "checksum_streaming_4", NULL);
    write_streaming_file(fn, strlen(STREAM_CONTENT) - 3, "", TRUE);
    g_free(fn);
    run_streaming_checksum_case("checksum_streaming_4", NULL, STREAM_SHA256,
                                TRUE, NULL);

    // The file has other data after the received data
    fn = lr_pathconcat(test_globals.tmpdir, "checksum_streaming_5", NULL);
    write_streaming_file(fn, strlen(STREAM_CONTENT), "other data", FALSE);
    g_free(fn);
    run_streaming_checksum_case("checksum_streaming_5", NULL, STREAM_SHA256,
                                FALSE, "checksum doesn't match");
}
END_TEST

Suite *
downloader_suite(void)
{
    Suite *s = suite_create("downloader");
    TCase *tc = tcase_create("Main");
    tcase_add_test(tc, test_downloader_no_list);
    tcase_add_test(tc, test_downloader_single_file);
    tcase_add_test(tc, test_downloader_single_file_2);
    tcase_add_test(tc, test_downloader_two_files);
    tcase_add_test(tc, test_downloader_three_files_with_error);
    tcase_add_test(tc, test_downloader_checksum);
    suite_add_tcase(s, tc);
    return s;
}

/* Tests that don't need an internet connection */
Suite *
downloader_local_suite(void)
{
    Suite *s = suite_create("downloader_local");
    TCase *tc = tcase_create("Main");
    tcase_add_test(tc, test_downloader_content_length_header);
    tcase_add_test(tc, test_downloader_checksum_streaming);
    suite_add_tcase(s, tc);
    return s;
}
