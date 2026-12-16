#define _GNU_SOURCE
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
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

typedef struct {
    const char *started_path;      // Must be scheduled when the transfer ends
    const char *not_started_path;  // Must still be queued when it ends
} ScheduleCheck;

static int
check_schedule(void *data, LrTransferStatus status, const char *msg)
{
    ScheduleCheck *check = data;

    ck_assert_msg(status == LR_TRANSFER_SUCCESSFUL, "Download failed: %s",
                  msg ? msg : "(no error message)");
    // Scheduling creates the destination, so the callback can check which
    // transfers were scheduled without measuring elapsed time.
    if (check && check->started_path)
        ck_assert_msg(g_file_test(check->started_path, G_FILE_TEST_EXISTS),
                      "A transfer of another handle was still queued");
    if (check && check->not_started_path)
        ck_assert_msg(!g_file_test(check->not_started_path, G_FILE_TEST_EXISTS),
                      "The handle ran more transfers than it allows");
    return LR_CB_OK;
}

/* Each handle's parallel download limit applies to its own targets. The
 * first handle allows one transfer, so its second target must wait, while
 * the target of the second handle runs alongside. Taking the limit of the
 * first handle for the whole batch would leave the second handle's target
 * queued; taking the highest limit would start both targets of the first
 * handle at once. */
START_TEST(test_downloader_mixed_handle_parallelism)
{
    GSList *targets = NULL;
    GError *err = NULL;
    LrHandle *handles[] = {lr_handle_init(), lr_handle_init()};
    char *paths[] = {lr_pathconcat(test_globals.tmpdir, "first_1", NULL),
                     lr_pathconcat(test_globals.tmpdir, "first_2", NULL),
                     lr_pathconcat(test_globals.tmpdir, "second", NULL)};
    LrHandle *target_handles[] = {handles[0], handles[0], handles[1]};
    ScheduleCheck first_check = {paths[2], paths[1]};
    ScheduleCheck *checks[] = {&first_check, NULL, NULL};

    ck_assert_ptr_nonnull(handles[0]);
    ck_assert_ptr_nonnull(handles[1]);
    ck_assert(lr_handle_setopt(handles[0], NULL, LRO_MAXPARALLELDOWNLOADS, 1L));
    ck_assert(lr_handle_setopt(handles[1], NULL, LRO_MAXPARALLELDOWNLOADS, 2L));

    for (int i = 0; i < 3; i++) {
        unlink(paths[i]);
        LrDownloadTarget *t = lr_downloadtarget_new(target_handles[i],
                                                    "file:///dev/null",
                                                    NULL, -1, paths[i], NULL,
                                                    0, FALSE, NULL, checks[i],
                                                    check_schedule, NULL,
                                                    NULL, 0, 0, NULL, FALSE, FALSE);
        ck_assert_ptr_nonnull(t);
        targets = g_slist_append(targets, t);
    }

    ck_assert(lr_download(targets, TRUE, &err));
    ck_assert_ptr_null(err);

    g_slist_free_full(targets, (GDestroyNotify) lr_downloadtarget_free);
    for (int i = 0; i < 2; i++)
        lr_handle_free(handles[i]);
    for (int i = 0; i < 3; i++) {
        unlink(paths[i]);
        g_free(paths[i]);
    }
}
END_TEST

/* LRO_MAXMIRRORTRIES of a handle applies to its own targets. The first
 * handle may try only one mirror, but the second handle has no limit, so
 * its target falls back to the second mirror after the first one fails. */
START_TEST(test_downloader_mixed_handle_maxmirrortries)
{
    GSList *targets = NULL;
    GError *err = NULL;
    GError *tmp_err = NULL;
    LrHandle *handles[] = {lr_handle_init(), lr_handle_init()};
    char *good_dir = lr_pathconcat(test_globals.tmpdir, "maxmirrortries", NULL);
    char *good_file = lr_pathconcat(good_dir, "file", NULL);
    char *good_url = g_strconcat("file://", good_dir, NULL);
    char *paths[] = {lr_pathconcat(test_globals.tmpdir, "maxmirrortries_1", NULL),
                     lr_pathconcat(test_globals.tmpdir, "maxmirrortries_2", NULL)};
    char *urls[] = {"file:///nonexistent-librepo-mirror", good_url, NULL};

    ck_assert_ptr_nonnull(handles[0]);
    ck_assert_ptr_nonnull(handles[1]);
    ck_assert_int_eq(g_mkdir_with_parents(good_dir, 0755), 0);
    ck_assert(g_file_set_contents(good_file, "content", -1, NULL));

    ck_assert(lr_handle_setopt(handles[0], NULL, LRO_MAXMIRRORTRIES, 1L));
    ck_assert(lr_handle_setopt(handles[1], NULL, LRO_URLS, urls));
    lr_handle_prepare_internal_mirrorlist(handles[1], FALSE, &tmp_err);
    ck_assert_ptr_null(tmp_err);

    LrDownloadTarget *first = lr_downloadtarget_new(handles[0], "file:///dev/null",
                                                    NULL, -1, paths[0], NULL,
                                                    0, FALSE, NULL, NULL, NULL,
                                                    NULL, NULL, 0, 0, NULL,
                                                    FALSE, FALSE);
    LrDownloadTarget *second = lr_downloadtarget_new(handles[1], "file",
                                                     NULL, -1, paths[1], NULL,
                                                     0, FALSE, NULL, NULL, NULL,
                                                     NULL, NULL, 0, 0, NULL,
                                                     FALSE, FALSE);
    ck_assert_ptr_nonnull(first);
    ck_assert_ptr_nonnull(second);
    targets = g_slist_append(targets, first);
    targets = g_slist_append(targets, second);

    ck_assert(lr_download(targets, FALSE, &err));
    ck_assert_ptr_null(err);
    ck_assert_msg(first->err == NULL, "Unexpected error: %s", first->err);
    ck_assert_msg(second->err == NULL, "Unexpected error: %s", second->err);

    g_slist_free_full(targets, (GDestroyNotify) lr_downloadtarget_free);
    for (int i = 0; i < 2; i++) {
        lr_handle_free(handles[i]);
        unlink(paths[i]);
        g_free(paths[i]);
    }
    unlink(good_file);
    rmdir(good_dir);
    g_free(good_file);
    g_free(good_dir);
    g_free(good_url);
}
END_TEST

/* Answer every connection with the response until killed. If notify_fd
 * is not -1, write a byte to it for every connection. */
static void
http_server(int sock, const char *response, int notify_fd)
{
    for (;;) {
        char buf[4096];
        int conn = accept(sock, NULL, NULL);
        if (conn < 0)
            continue;
        ssize_t r = read(conn, buf, sizeof(buf));  // The request is ignored
        // Notify before responding, so the byte is in the pipe by the time
        // the client sees the response
        if (notify_fd != -1)
            r = write(notify_fd, "c", 1);
        r = write(conn, response, strlen(response));
        (void) r;
        close(conn);
    }
}

/* Listen on a free port of the loopback interface and serve the response
 * from a child process. Returns the pid of the child. */
static pid_t
start_http_server(const char *response, int notify_fd, int *port)
{
    struct sockaddr_in addr = {0};
    socklen_t addr_len = sizeof(addr);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    ck_assert_int_eq(bind(sock, (struct sockaddr *) &addr, sizeof(addr)), 0);
    ck_assert_int_eq(listen(sock, 8), 0);
    ck_assert_int_eq(getsockname(sock, (struct sockaddr *) &addr, &addr_len), 0);

    pid_t server = fork();
    ck_assert_int_ge(server, 0);
    if (server == 0)
        http_server(sock, response, notify_fd);
    close(sock);

    *port = ntohs(addr.sin_port);
    return server;
}

static void
stop_http_server(pid_t server)
{
    // SIGKILL: the server inherited check's SIGTERM handler, which would
    // forward the signal to the whole process group
    kill(server, SIGKILL);
    waitpid(server, NULL, 0);
}

/* LRO_ALLOWEDMIRRORFAILURES of a handle applies to its own targets. A
 * target with a complete URL is retried until the number of tries reaches
 * the value of its handle, not that of the first handle. */
START_TEST(test_downloader_mixed_handle_allowed_mirror_failures)
{
    const char *response = "HTTP/1.1 404 Not Found\r\n"
                           "Content-Length: 0\r\n"
                           "Connection: close\r\n"
                           "\r\n";
    GSList *targets = NULL;
    GError *err = NULL;
    LrHandle *handles[] = {lr_handle_init(), lr_handle_init()};
    char *paths[] = {lr_pathconcat(test_globals.tmpdir, "allowed_failures_1", NULL),
                     lr_pathconcat(test_globals.tmpdir, "allowed_failures_2", NULL)};
    int notify[2];
    int port;

    ck_assert_int_eq(pipe(notify), 0);
    pid_t server = start_http_server(response, notify[1], &port);
    close(notify[1]);

    ck_assert_ptr_nonnull(handles[0]);
    ck_assert_ptr_nonnull(handles[1]);
    ck_assert(lr_handle_setopt(handles[0], NULL, LRO_ALLOWEDMIRRORFAILURES, 1L));
    ck_assert(lr_handle_setopt(handles[1], NULL, LRO_ALLOWEDMIRRORFAILURES, 3L));
    ck_assert(lr_handle_setopt(handles[1], NULL, LRO_PROXY, ""));

    gchar *url = g_strdup_printf("http://127.0.0.1:%d/file", port);
    LrDownloadTarget *first = lr_downloadtarget_new(handles[0], "file:///dev/null",
                                                    NULL, -1, paths[0], NULL,
                                                    0, FALSE, NULL, NULL, NULL,
                                                    NULL, NULL, 0, 0, NULL,
                                                    FALSE, FALSE);
    LrDownloadTarget *second = lr_downloadtarget_new(handles[1], url,
                                                     NULL, -1, paths[1], NULL,
                                                     0, FALSE, NULL, NULL, NULL,
                                                     NULL, NULL, 0, 0, NULL,
                                                     FALSE, FALSE);
    ck_assert_ptr_nonnull(first);
    ck_assert_ptr_nonnull(second);
    targets = g_slist_append(targets, first);
    targets = g_slist_append(targets, second);

    ck_assert(lr_download(targets, FALSE, &err));
    ck_assert_ptr_null(err);
    ck_assert_msg(first->err == NULL, "Unexpected error: %s", first->err);
    ck_assert_ptr_nonnull(second->err);

    stop_http_server(server);

    int requests = 0;
    char c;
    while (read(notify[0], &c, 1) == 1)
        requests++;
    close(notify[0]);
    ck_assert_int_eq(requests, 3);

    g_slist_free_full(targets, (GDestroyNotify) lr_downloadtarget_free);
    for (int i = 0; i < 2; i++) {
        lr_handle_free(handles[i]);
        unlink(paths[i]);
        g_free(paths[i]);
    }
    g_free(url);
}
END_TEST

/* LRO_MAXDOWNLOADSPERMIRROR of a handle applies to its own targets.
 * The first handle allows a single connection to its mirror, so its
 * second target must wait until the first one finishes, while the
 * second handle allows two connections and starts both of its targets
 * right away. Taking the limit of the first handle for the whole batch
 * would keep the second handle's second target queued too. */
START_TEST(test_downloader_mixed_handle_maxdownloadspermirror)
{
    GSList *targets = NULL;
    GError *err = NULL;
    GError *tmp_err = NULL;
    LrHandle *handles[] = {lr_handle_init(), lr_handle_init()};
    char *good_dir = lr_pathconcat(test_globals.tmpdir, "maxdownloadspermirror", NULL);
    char *good_file = lr_pathconcat(good_dir, "file", NULL);
    char *good_url = g_strconcat("file://", good_dir, NULL);
    char *paths[] = {lr_pathconcat(test_globals.tmpdir, "maxdownloadspermirror_a1", NULL),
                     lr_pathconcat(test_globals.tmpdir, "maxdownloadspermirror_a2", NULL),
                     lr_pathconcat(test_globals.tmpdir, "maxdownloadspermirror_b1", NULL),
                     lr_pathconcat(test_globals.tmpdir, "maxdownloadspermirror_b2", NULL)};
    char *urls[] = {good_url, NULL};
    LrHandle *target_handles[] = {handles[0], handles[0], handles[1], handles[1]};
    // When the first target of the first handle finishes, its second
    // target must still be queued (the handle's mirror allows a single
    // connection) while both targets of the second handle must have
    // been scheduled (its mirror allows two).
    ScheduleCheck first_check = {paths[3], paths[1]};
    ScheduleCheck *checks[] = {&first_check, NULL, NULL, NULL};

    ck_assert_ptr_nonnull(handles[0]);
    ck_assert_ptr_nonnull(handles[1]);
    ck_assert_int_eq(g_mkdir_with_parents(good_dir, 0755), 0);
    ck_assert(g_file_set_contents(good_file, "content", -1, NULL));

    ck_assert(lr_handle_setopt(handles[0], NULL, LRO_MAXDOWNLOADSPERMIRROR, 1L));
    ck_assert(lr_handle_setopt(handles[1], NULL, LRO_MAXDOWNLOADSPERMIRROR, 2L));
    for (int i = 0; i < 2; i++) {
        ck_assert(lr_handle_setopt(handles[i], NULL, LRO_URLS, urls));
        lr_handle_prepare_internal_mirrorlist(handles[i], FALSE, &tmp_err);
        ck_assert_ptr_null(tmp_err);
    }

    for (int i = 0; i < 4; i++) {
        unlink(paths[i]);
        LrDownloadTarget *t = lr_downloadtarget_new(target_handles[i], "file",
                                                    NULL, -1, paths[i], NULL,
                                                    0, FALSE, NULL, checks[i],
                                                    check_schedule, NULL,
                                                    NULL, 0, 0, NULL, FALSE, FALSE);
        ck_assert_ptr_nonnull(t);
        targets = g_slist_append(targets, t);
    }

    ck_assert(lr_download(targets, TRUE, &err));
    ck_assert_ptr_null(err);

    g_slist_free_full(targets, (GDestroyNotify) lr_downloadtarget_free);
    for (int i = 0; i < 2; i++)
        lr_handle_free(handles[i]);
    for (int i = 0; i < 4; i++) {
        unlink(paths[i]);
        g_free(paths[i]);
    }
    unlink(good_file);
    rmdir(good_dir);
    g_free(good_file);
    g_free(good_dir);
    g_free(good_url);
}
END_TEST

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
    int port;

    pid_t server = start_http_server(response, -1, &port);

    // No proxy for the local transfer
    LrHandle *handle = lr_handle_init();
    ck_assert_ptr_nonnull(handle);
    ck_assert(lr_handle_setopt(handle, NULL, LRO_PROXY, ""));

    gchar *url = g_strdup_printf("http://127.0.0.1:%d/file", port);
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

    stop_http_server(server);
    lr_handle_free(handle);
    lr_free(fn);
    g_free(url);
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
    tcase_add_test(tc, test_downloader_mixed_handle_parallelism);
    tcase_add_test(tc, test_downloader_mixed_handle_maxmirrortries);
    tcase_add_test(tc, test_downloader_mixed_handle_allowed_mirror_failures);
    tcase_add_test(tc, test_downloader_mixed_handle_maxdownloadspermirror);
    tcase_add_test(tc, test_downloader_content_length_header);
    suite_add_tcase(s, tc);
    return s;
}
