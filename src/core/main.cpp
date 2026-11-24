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
#include <signal.h>
#include <ctime>

bool isListner(int fd, const std::vector<int>& listners) {
    for (size_t i = 0; i < listners.size(); i++)
        if (fd == listners[i])
            return true;
    return false;
}

static void setNonBlocking(int fd)
{
    fcntl(fd, F_SETFL, O_NONBLOCK);
}

static int createListner(int port) {
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1)
    {
        perror("socket!");
        return -1;
    }

    int enabled = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR,
                   &enabled, sizeof(enabled)) == -1)
    {
        perror("setsockopt!");
        close(socket_fd);
        return -1;
    }

    struct sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);

    if (bind(socket_fd, (sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind!");
        close(socket_fd);
        return -1;
    }
    if (listen(socket_fd, SOMAXCONN) < 0)
    {
        perror("listen!");
        close(socket_fd);
        return -1;
    }
    setNonBlocking(socket_fd);
    printf("server listening on port %d...\n", port);
    return socket_fd;
}

int main()
{
    signal(SIGPIPE, SIG_IGN);
    std::vector<int> ports;
    std::vector<int> listners;
    ports.push_back(8080);
    ports.push_back(8081);
    ports.push_back(9000);
    std::vector<pollfd> fds;
    pollfd p;
    for (size_t k = 0; k < ports.size(); k++)
    {
        int fd = createListner(ports[k]);
        if (fd < 0) {
            perror("create listner!");
            return 1;
        }
        listners.push_back(fd);
        p.fd = fd;
        p.events = POLLIN;
        p.revents = 0;
        fds.push_back(p);
    }
    std::map<int, std::string> inbuf;
    std::map<int, std::string> outbuf;
    std::map<int, size_t> sent;
    std::map<int, time_t> lastActivity;
    while (true)
    {
        int ready = poll(&fds[0], fds.size(), 1000);
        if (ready < 0)
        {
            perror("poll!");
            break;
        }
        for (size_t i = 0; i < fds.size(); i++)
        {
            if (fds[i].revents == 0)
                continue;
            else if (isListner(fds[i].fd, listners))
            {
                int client_fd = accept(fds[i].fd, NULL, NULL);
                if (client_fd < 0)
                {
                    perror("accept!");
                    continue;
                }
                printf("client connected!, fd = %d\n", client_fd);
                lastActivity[client_fd] = time(NULL);
                setNonBlocking(client_fd);
                pollfd np;
                np.fd = client_fd;
                np.events = POLLIN;
                np.revents = 0;
                fds.push_back(np);
            }
            else
            {
                if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL))
                {
                    outbuf.erase(fds[i].fd);
                    sent.erase(fds[i].fd);
                    inbuf.erase(fds[i].fd);
                    lastActivity.erase(fds[i].fd);
                    close(fds[i].fd);
                    fds.erase(fds.begin() + i);
                    i--;
                }
                else if (fds[i].revents & POLLIN)
                {
                    char buf[4096];
                    ssize_t n = recv(fds[i].fd, buf, sizeof(buf), 0);
                    if (n > 0)
                    {
                        inbuf[fds[i].fd].append(buf, n);
                        lastActivity[fds[i].fd] = time(NULL);
                        if (inbuf[fds[i].fd].find("\r\n\r\n") != std::string::npos)
                        {
                            std::string body(5 * 1024 * 1024, 'a');
                            std::ostringstream oss;
                            oss << body.size();
                            std::string response =
                                "HTTP/1.1 200 OK\r\n"
                                "Content-Type: text/plain\r\n"
                                "Connection: close\r\n"
                                "Content-Length: " +
                                oss.str() + "\r\n"
                                            "\r\n" +
                                body;
                            outbuf[fds[i].fd] = response;
                            sent[fds[i].fd] = 0;
                            fds[i].events = POLLOUT;
                        }
                    }
                    else
                    {
                        printf("client fd=%d is disconnected\n", fds[i].fd);
                        inbuf.erase(fds[i].fd);
                        close(fds[i].fd);
                        lastActivity.erase(fds[i].fd);
                        fds.erase(fds.begin() + i);
                        i--;
                    }
                }
                else if (fds[i].revents & POLLOUT)
                {
                    ssize_t n = send(fds[i].fd, outbuf[fds[i].fd].c_str() + sent[fds[i].fd],
                                     outbuf[fds[i].fd].size() - sent[fds[i].fd], 0);
                    if (n <= 0)
                    {
                        outbuf.erase(fds[i].fd);
                        sent.erase(fds[i].fd);
                        inbuf.erase(fds[i].fd);
                        lastActivity.erase(fds[i].fd);
                        close(fds[i].fd);
                        fds.erase(fds.begin() + i);
                        i--;
                    }
                    else
                    {
                        lastActivity[fds[i].fd] = time(NULL);
                        sent[fds[i].fd] += n;
                        if (sent[fds[i].fd] == outbuf[fds[i].fd].size())
                        {
                            outbuf.erase(fds[i].fd);
                            sent.erase(fds[i].fd);
                            inbuf.erase(fds[i].fd);
                            lastActivity.erase(fds[i].fd);
                            close(fds[i].fd);
                            fds.erase(fds.begin() + i);
                            i--;
                        }
                    }
                }
            }
        }
        time_t now = time(NULL);
        for (size_t j = fds.size(); j-- > listners.size(); )
        {
            if (now - lastActivity[fds[j].fd] > 10)
            {
                printf("client fd=%d timed out\n", fds[j].fd);
                inbuf.erase(fds[j].fd);
                outbuf.erase(fds[j].fd);
                sent.erase(fds[j].fd);
                lastActivity.erase(fds[j].fd);
                close(fds[j].fd);
                fds.erase(fds.begin() + j);
            }
        }
        
    }
    for (size_t l = 0; l < listners.size(); l++)
        close(listners[l]);
    return 0;
}
