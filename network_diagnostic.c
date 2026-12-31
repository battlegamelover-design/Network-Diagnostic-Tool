
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <ifaddrs.h>

void check_connectivity() {
    printf("\nChecking internet connectivity...\n");

    int result = system("ping -c 1 -W 3 1.1.1.1");

    if (result == 0)
        printf("\n[+] Internet is reachable!\n");
    else
        printf("\n[-] Connection failed!\n");
}

void dns_lookup() {
    char hostname[256];

    printf("\nEnter domain name: ");
    scanf("%255s", hostname);

    struct addrinfo hints = {0};
    struct addrinfo *result, *rp;
    char ip[INET6_ADDRSTRLEN];

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(hostname, NULL, &hints, &result);

    if (status != 0) {
        printf("\n[-] DNS lookup failed: %s\n",
               gai_strerror(status));
        return;
    }

    printf("\n[+] DNS lookup successful!\n");

    for (rp = result; rp != NULL; rp = rp->ai_next) {
        void *address;

        if (rp->ai_family == AF_INET) {
            address = &((struct sockaddr_in *)
                        rp->ai_addr)->sin_addr;
        } else if (rp->ai_family == AF_INET6) {
            address = &((struct sockaddr_in6 *)
                        rp->ai_addr)->sin6_addr;
        } else {
            continue;
        }

        inet_ntop(rp->ai_family, address, ip, sizeof(ip));
        printf("IP Address: %s\n", ip);
    }

    freeaddrinfo(result);
}

void check_latency() {
    printf("\nChecking network latency...\n");
    system("ping -c 4 -W 3 1.1.1.1");
}

void network_information() {
    struct ifaddrs *interfaces, *ifa;
    char address[INET6_ADDRSTRLEN];

    if (getifaddrs(&interfaces) == -1) {
        perror("getifaddrs");
        return;
    }

    printf("\n--- NETWORK INFORMATION ---\n");

    for (ifa = interfaces; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL)
            continue;

        int family = ifa->ifa_addr->sa_family;

        if (family == AF_INET || family == AF_INET6) {
            void *addr;

            if (family == AF_INET)
                addr = &((struct sockaddr_in *)
                         ifa->ifa_addr)->sin_addr;
            else
                addr = &((struct sockaddr_in6 *)
                         ifa->ifa_addr)->sin6_addr;

            inet_ntop(family, addr, address, sizeof(address));

            printf("\nInterface: %s\n", ifa->ifa_name);
            printf("Address: %s\n", address);
        }
    }

    freeifaddrs(interfaces);
}

void show_menu() {
    printf("\n====================================\n");
    printf("       NETWORK DIAGNOSTIC TOOL\n");
    printf("====================================\n");
    printf("1. Check Internet Connectivity\n");
    printf("2. DNS Lookup\n");
    printf("3. Check Network Latency\n");
    printf("4. Display Network Information\n");
    printf("5. Exit\n");
    printf("====================================\n");
    printf("Enter your choice: ");
}

int main() {
    int choice;

    printf("\nWelcome to Network Diagnostic Tool!\n");

    while (1) {
        show_menu();

        if (scanf("%d", &choice) != 1) {
            printf("\nInvalid input!\n");
            return 1;
        }

        switch (choice) {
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
                printf("\nThank you for using Network Diagnostic Tool!\n");
                return 0;

            default:
                printf("\nInvalid choice! Try again.\n");
        }
    }

    return 0;
}

