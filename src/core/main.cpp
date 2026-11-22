#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <sstream>
#include <vector>
#include <poll.h>
#include <fcntl.h>
#include <map>

static void setNonBlocking(int fd) {
    fcntl(fd, F_SETFL, O_NONBLOCK);
}

int main()
{
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1)
    {
        perror("socket!");
        return 1;
    }

    int enabled = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR,
                   &enabled, sizeof(enabled)) == -1)
    {
        perror("setsockopt!");
        close(socket_fd);
        return 1;
    }

    const int PORT = 8080;
    struct sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(socket_fd, (sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind!");
        close(socket_fd);
        return 1;
    }
    if (listen(socket_fd, SOMAXCONN) < 0)
    {
        perror("listen!");
        close(socket_fd);
        return 1;
    }
    printf("server listening on port %d...\n", PORT);
    std::vector<pollfd> fds;
    pollfd p;
    p.fd = socket_fd;
    p.events = POLLIN;
    p.revents = 0;
    fds.push_back(p);
    std::map<int, std::string> inbuf;
    while (true)
    {
        int ready = poll(&fds[0], fds.size(), -1);
        if (ready < 0)
        {
            perror("poll!");
            break;
        }
        for (size_t i = 0; i < fds.size(); i++)
        {
            if (fds[i].revents == 0)
                continue;
            else if (fds[i].fd == socket_fd) {
                int client_fd = accept(socket_fd, NULL, NULL);
                if (client_fd < 0) {
                    perror("accept!");
                    continue;
                }
                printf("client connected!, fd = %d\n", client_fd);
                setNonBlocking(client_fd);
                pollfd np;
                np.fd = client_fd;
                np.events = POLLIN;
                np.revents = 0;
                fds.push_back(np);
            }
            else {
                char buf[4096];
                ssize_t n = recv(fds[i].fd, buf, sizeof(buf), 0);
                if (n > 0) {
                    // send(fds[i].fd, "hello from server", 17, 0);
                    // write(1, buf, n);
                    inbuf[fds[i].fd].append(buf, n);
                    if (inbuf[fds[i].fd].find("\r\n\r\n") != std::string::npos)
                        fds[i].events = POLLOUT;
                }
                else {
                    printf("client fd=%d is disconnected\n", fds[i].fd);
                    close(fds[i].fd);
                    fds.erase(fds.begin() + i);
                    i--;
                }
            }
        }
        
        // if (fds[0].revents & POLLIN)
        // {
        //     int client_fd = accept(socket_fd, NULL, NULL);
        //     if (client_fd < 0)
        //     {
        //         perror("accept!");
        //         continue;
        //     }
        //     printf("client connected!, fd = %d\n", client_fd);
        //     close(client_fd);
        // }
        // int client_fd = accept(socket_fd, NULL, NULL);
        // if (client_fd < 0)
        // {
        //     perror("accept!");
        //     continue;
        // }
        // printf("client connected!, fd = %d\n", client_fd);
        // char buf[4096];
        // ssize_t n = recv(client_fd, buf, sizeof(buf), 0);
        // if (n > 0)
        // {
        //     std::string body = "Hello, world!";
        //     std::ostringstream oss;
        //     oss << body.size();

        //     std::string response =
        //         "HTTP/1.1 200 OK\r\n"
        //         "Content-Type: text/plain\r\n"
        //         "Content-Length: " +
        //         oss.str() + "\r\n"
        //                     "\r\n" +
        //         body;
        //     write(1, buf, n);
        //     ssize_t sent = send(client_fd, response.c_str(), response.size(), 0);
        //     if (sent < 0)
        //         perror("send!");
        //     else if ((size_t)sent != response.size())
        //         printf("partial send: %zd of %zu\n", sent, response.size());
        // }
        // else if (n == 0)
        // {
        //     printf("client closed!\n");
        // }
        // else
        //     perror("recv!");
        // close(client_fd);
    }
    close(socket_fd);
    return 0;
}
