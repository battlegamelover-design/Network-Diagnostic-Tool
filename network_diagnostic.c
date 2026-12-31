#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <net/if.h>

#define BUFFER_SIZE 256
#ifndef DEFAULT_HOST
#define DEFAULT_HOST "1.1.1.1"
#endif

static void show_menu(void);
static char *trim_whitespace(char *str);
static int read_line(char *buffer, size_t size);
static int read_choice(int *choice);
static int format_sockaddr(const struct sockaddr *addr, char *buf,
                           socklen_t buf_size, const char **family_out);
static int run_ping(int count);
static int check_connectivity(void);
static int dns_lookup(void);
static int check_latency(void);
static int network_information(void);

static void show_menu(void)
{
    puts("\n======================================");
    puts("       NETWORK DIAGNOSTIC TOOL");
    puts("             VERSION 2.0");
    puts("======================================");
    puts("1. Check Internet Connectivity");
    puts("2. DNS Lookup");
    puts("3. Check Network Latency");
    puts("4. Display Network Information");
    puts("5. Exit");
    puts("======================================");
    printf("Enter your choice: ");
    fflush(stdout);
}

static char *trim_whitespace(char *str)
{
    char *start = str;
    size_t len;

    while (*start != '\0' && isspace((unsigned char)*start))
        start++;

    if (start != str)
        memmove(str, start, strlen(start) + 1);

    len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1]))
    {
        str[len - 1] = '\0';
        len--;
    }

    return str;
}

/*
 * Returns:
 *   1  on success
 *   0  on clean EOF
 *  -1  if the line exceeded buffer size (remainder discarded)
 *  -2  on input error (ferror)
 */
static int read_line(char *buffer, size_t size)
{
    size_t len;

    if (buffer == NULL || size == 0)
        return -2;

    if (fgets(buffer, (int)size, stdin) == NULL)
        return ferror(stdin) ? -2 : 0;

    len = strlen(buffer);

    if (len > 0 && buffer[len - 1] == '\n')
        buffer[len - 1] = '\0';
    else if (!feof(stdin))
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
        if (ferror(stdin))
            return -2;
        return -1;
    }

    return 1;
}

static int read_choice(int *choice)
{
    char input[BUFFER_SIZE];
    char *trimmed;
    int result = read_line(input, sizeof(input));

    if (result <= 0)
        return result;

    trimmed = trim_whitespace(input);

    if (trimmed[0] < '1' || trimmed[0] > '5' || trimmed[1] != '\0')
        return -1;

    *choice = trimmed[0] - '0';
    return 1;
}

/*
 * Returns:
 *   1  on success
 *   0  if address family is unsupported (neither IPv4 nor IPv6)
 *  -1  if inet_ntop failed
 */
static int format_sockaddr(const struct sockaddr *addr, char *buf,
                           socklen_t buf_size, const char **family_out)
{
    if (addr == NULL)
        return 0;

    if (addr->sa_family == AF_INET)
    {
        struct sockaddr_in sin;
        memcpy(&sin, addr, sizeof(sin));
        *family_out = "IPv4";
        return inet_ntop(AF_INET, &sin.sin_addr, buf, buf_size) != NULL ? 1 : -1;
    }

    if (addr->sa_family == AF_INET6)
    {
        struct sockaddr_in6 sin6;
        memcpy(&sin6, addr, sizeof(sin6));
        *family_out = "IPv6";
        return inet_ntop(AF_INET6, &sin6.sin6_addr, buf, buf_size) != NULL ? 1 : -1;
    }

    return 0;
}

/*
 * Returns:
 *    0  if ping succeeded
 *   >0  ping exit status (127 if ping executable could not be run)
 *   -1  on fork/waitpid failure
 *   -2  if ping was terminated by a signal
 */
static int run_ping(int count)
{
    char count_arg[16];
    pid_t pid;
    int status;

    snprintf(count_arg, sizeof(count_arg), "%d", count);

    fflush(stdout);

    pid = fork();

    if (pid < 0)
    {
        perror("Unable to start ping");
        return -1;
    }

    if (pid == 0)
    {
        execlp("ping", "ping", "-c", count_arg,
               "-W", "3", DEFAULT_HOST, (char *)NULL);

        perror("Unable to execute ping");
        _exit(127);
    }

    while (waitpid(pid, &status, 0) < 0)
    {
        if (errno == EINTR)
            continue;

        fflush(stdout);
        perror("waitpid");
        return -1;
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    if (WIFSIGNALED(status))
        return -2;

    return -1;
}

static int check_connectivity(void)
{
    int result;

    puts("\n[+] Checking internet connectivity...");

    result = run_ping(1);

    if (result == 0)
        puts("[+] Internet connection is reachable!");
    else if (result == 127)
        puts("[-] ping utility is unavailable in PATH.");
    else if (result == -2)
        puts("[-] Connectivity test was interrupted by a signal.");
    else
        puts("[-] Connectivity test failed.");

    return result;
}

static int dns_lookup(void)
{
    char hostname[BUFFER_SIZE];
    int input_result;
    struct addrinfo hints;
    struct addrinfo *results = NULL;
    struct addrinfo *current;
    int status;
    int found = 0;

    printf("\nEnter domain name: ");
    fflush(stdout);

    input_result = read_line(hostname, sizeof(hostname));

    if (input_result == 0)
    {
        puts("[-] Input closed before domain name was entered.");
        return -1;
    }

    if (input_result == -2)
    {
        puts("[-] Failed to read domain name.");
        return -1;
    }

    if (input_result < 0)
    {
        puts("[-] Domain name is too long.");
        return -1;
    }

    trim_whitespace(hostname);

    if (hostname[0] == '\0')
    {
        puts("[-] Domain name cannot be empty.");
        return -1;
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    status = getaddrinfo(hostname, NULL, &hints, &results);

    if (status != 0)
    {
        fflush(stdout);
        fprintf(stderr, "[-] DNS lookup failed: %s\n",
                gai_strerror(status));
        return -1;
    }

    puts("\n[+] DNS lookup successful!");

    for (current = results; current != NULL; current = current->ai_next)
    {
        char address[INET6_ADDRSTRLEN];
        const char *family = NULL;
        int fmt_result = format_sockaddr(current->ai_addr, address,
                                         (socklen_t)sizeof(address), &family);

        if (fmt_result == 1)
        {
            printf("%s Address: %s\n", family, address);
            found++;
        }
        else if (fmt_result < 0)
        {
            fflush(stdout);
            perror("inet_ntop");
        }
    }

    freeaddrinfo(results);

    if (found == 0)
        puts("[-] No printable IP addresses were found.");

    return found > 0 ? 0 : -1;
}

static int check_latency(void)
{
    int result;

    puts("\n[+] Measuring network latency...");
    puts("[+] Sending four ping requests...");

    result = run_ping(4);

    if (result == 0)
        puts("[+] Latency test completed.");
    else if (result == 127)
        puts("[-] ping utility is unavailable in PATH.");
    else if (result == -2)
        puts("[-] Latency test was interrupted by a signal.");
    else
        puts("[-] Latency test failed.");

    return result;
}

static int network_information(void)
{
    struct ifaddrs *interfaces = NULL;
    struct ifaddrs *current;
    int found = 0;

    if (getifaddrs(&interfaces) == -1)
    {
        fflush(stdout);
        perror("getifaddrs");
        return -1;
    }

    puts("\n========== NETWORK INFORMATION ==========");

    for (current = interfaces; current != NULL; current = current->ifa_next)
    {
        char address[INET6_ADDRSTRLEN];
        const char *type = NULL;
        int fmt_result = format_sockaddr(current->ifa_addr, address,
                                         (socklen_t)sizeof(address), &type);

        if (fmt_result == 0)
            continue;

        if (fmt_result < 0)
        {
            fflush(stdout);
            perror("inet_ntop");
            continue;
        }

        printf("\nInterface : %s\n", current->ifa_name);
        printf("Type      : %s\n", type);
        printf("Address   : %s\n", address);
        printf("Status    : %s\n",
               (current->ifa_flags & IFF_UP) ? "UP" : "DOWN");

        found++;
    }

    freeifaddrs(interfaces);

    if (found == 0)
        puts("[-] No network addresses found.");

    puts("\n=========================================");

    return found > 0 ? 0 : -1;
}

int main(void)
{
    int choice;

    puts("\nWelcome to Network Diagnostic Tool 2.0");

    while (1)
    {
        int result;

        show_menu();

        result = read_choice(&choice);

        if (result == 0)
        {
            puts("\nInput closed. Exiting safely.");
            return 0;
        }

        if (result == -2)
        {
            fflush(stdout);
            fputs("\n[-] Input error. Exiting.\n", stderr);
            return 1;
        }

        if (result < 0)
        {
            puts("[-] Invalid input! Enter a number from 1 to 5.");
            continue;
        }

        switch (choice)
        {
            case 1:
                check_connectivity();
                break;

            case 2:
                dns_lookup();
                break;

            case 3:
                check_latency();
                break;

            case 4:
                network_information();
                break;

            case 5:
                puts("\nThank you for using Network Diagnostic Tool 2.0!");
                return 0;

            default:
                puts("[-] Unexpected menu choice.");
                break;
        }
    }
}
