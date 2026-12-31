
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
#ifndef IFF_UP
#define IFF_UP 0x1
#endif

#define BUFFER_SIZE 256
#define DEFAULT_HOST "1.1.1.1"

static void show_menu(void);
static int read_line(char *buffer, size_t size);
static int read_choice(int *choice);
static int check_connectivity(void);
static int dns_lookup(void);
static int check_latency(void);
static int network_information(void);
static int run_ping(int count);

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
    printf("======================================\n");
    printf("Enter your choice: ");
    fflush(stdout);
}

static int read_line(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;

    size_t len = strlen(buffer);

    if (len > 0 && buffer[len - 1] == '\n')
        buffer[len - 1] = '\0';
    else if (!feof(stdin))
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
        return -1;
    }

    return 1;
}

static int read_choice(int *choice)
{
    char input[BUFFER_SIZE];
    char *end;
    long value;

    int result = read_line(input, sizeof(input));

    if (result <= 0)
        return result;

    errno = 0;
    value = strtol(input, &end, 10);

    while (isspace((unsigned char)*end))
        end++;

    if (end == input || *end != '\0' ||
        errno == ERANGE || value < 1 || value > 5)
        return -1;

    *choice = (int)value;
    return 1;
}

static int run_ping(int count)
{
    char count_arg[16];

    snprintf(count_arg, sizeof(count_arg), "%d", count);

    fflush(stdout);

    pid_t pid = fork();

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

    int status;

    while (waitpid(pid, &status, 0) < 0)
    {
        if (errno == EINTR)
            continue;

        perror("waitpid");
        return -1;
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    return -1;
}

static int check_connectivity(void)
{
    puts("\n[+] Checking internet connectivity...");

    int result = run_ping(1);

    if (result == 0)
        puts("[+] Internet connection is reachable!");
    else
        puts("[-] Connectivity test failed or ping is unavailable.");

    return result;
}

static int dns_lookup(void)
{
    char hostname[BUFFER_SIZE];

    printf("\nEnter domain name: ");
    fflush(stdout);

    int input_result = read_line(hostname, sizeof(hostname));

    if (input_result <= 0)
    {
        puts("[-] Invalid or incomplete input.");
        return -1;
    }

    if (hostname[0] == '\0')
    {
        puts("[-] Domain name cannot be empty.");
        return -1;
    }

    struct addrinfo hints;
    struct addrinfo *results = NULL;
    struct addrinfo *current;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(hostname, NULL, &hints, &results);

    if (status != 0)
    {
        fprintf(stderr, "[-] DNS lookup failed: %s\n",
                gai_strerror(status));
        return -1;
    }

    puts("\n[+] DNS lookup successful!");

    int found = 0;

    for (current = results; current != NULL; current = current->ai_next)
    {
        char address[INET6_ADDRSTRLEN];
        void *source = NULL;
        const char *family = NULL;

        if (current->ai_family == AF_INET)
        {
            source = &((struct sockaddr_in *)current->ai_addr)->sin_addr;
            family = "IPv4";
        }
        else if (current->ai_family == AF_INET6)
        {
            source = &((struct sockaddr_in6 *)current->ai_addr)->sin6_addr;
            family = "IPv6";
        }
        else
            continue;

        if (inet_ntop(current->ai_family, source,
                      address, sizeof(address)) != NULL)
        {
            printf("%s Address: %s\n", family, address);
            found++;
        }
    }

    freeaddrinfo(results);

    if (found == 0)
        puts("[-] No printable IP addresses were found.");

    return found > 0 ? 0 : -1;
}

static int check_latency(void)
{
    puts("\n[+] Measuring network latency...");
    puts("[+] Sending four ping requests...");

    int result = run_ping(4);

    if (result == 0)
        puts("[+] Latency test completed.");
    else
        puts("[-] Latency test failed or was interrupted.");

    return result;
}

static int network_information(void)
{
    struct ifaddrs *interfaces = NULL;
    struct ifaddrs *current;

    if (getifaddrs(&interfaces) == -1)
    {
        perror("getifaddrs");
        return -1;
    }

    puts("\n========== NETWORK INFORMATION ==========");

    int found = 0;

    for (current = interfaces; current != NULL; current = current->ifa_next)
    {
        if (current->ifa_addr == NULL)
            continue;

        int family = current->ifa_addr->sa_family;

        if (family != AF_INET && family != AF_INET6)
            continue;

        char address[INET6_ADDRSTRLEN];
        void *source = NULL;
        const char *type = NULL;

        if (family == AF_INET)
        {
            source = &((struct sockaddr_in *)
                       current->ifa_addr)->sin_addr;
            type = "IPv4";
        }
        else
        {
            source = &((struct sockaddr_in6 *)
                       current->ifa_addr)->sin6_addr;
            type = "IPv6";
        }

        if (inet_ntop(family, source, address, sizeof(address)) == NULL)
        {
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
        show_menu();

        int result = read_choice(&choice);

        if (result == 0)
        {
            puts("\nInput closed. Exiting safely.");
            return 0;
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
        }
    }
}

