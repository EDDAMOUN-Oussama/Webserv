#include "config/Router.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

static int tests = 0;

static void require(bool condition, const std::string &message)
{
    ++tests;

    if (!condition)
    {
        std::cerr << "FAIL " << tests << ": "
                  << message << std::endl;
        std::exit(EXIT_FAILURE);
    }
}

static void addLocation(ServerConfig &server,
                        const std::string &path)
{
    LocationConfig location;

    location.path = path;
    server.locations.push_back(location);
}

static void expectLocation(const Router &router,
                           const ServerConfig &server,
                           const std::string &urlPath,
                           const std::string &expectedPath)
{
    const LocationConfig *result =
        router.matchLocation(server, urlPath);

    require(result != NULL,
            "Expected a matching location for " + urlPath);

    require(result->path == expectedPath,
            "Wrong location for " + urlPath +
            ": expected " + expectedPath +
            ", got " + result->path);
}

static void expectNoLocation(const Router &router,
                             const ServerConfig &server,
                             const std::string &urlPath)
{
    const LocationConfig *result =
        router.matchLocation(server, urlPath);

    require(result == NULL,
            "Expected no matching location for " + urlPath);
}

int main()
{
    Router router;

    // TEST GROUP 1: Basic and longest-prefix matching.

    ServerConfig server;

    addLocation(server, "/");
    addLocation(server, "/images");
    addLocation(server, "/images/icons");
    addLocation(server, "/api");
    addLocation(server, "/app");

    expectLocation(router, server, "/", "/");
    expectLocation(router, server, "/images", "/images");

    expectLocation(router, server,
                   "/images/cat.png", "/images");

    expectLocation(router, server,
                   "/images/icons", "/images/icons");

    expectLocation(router, server,
                   "/images/icons/home.svg", "/images/icons");

    expectLocation(router, server,
                   "/images/iconsBackup", "/images");

    // TEST GROUP 2: Path boundaries.

    expectLocation(router, server,
                   "/imagesBackup", "/");

    expectLocation(router, server,
                   "/app", "/app");

    expectLocation(router, server,
                   "/app/dashboard", "/app");

    expectLocation(router, server,
                   "/apple", "/");

    expectLocation(router, server,
                   "/app2", "/");

    // TEST GROUP 3: Other locations and fallback.

    expectLocation(router, server,
                   "/api", "/api");

    expectLocation(router, server,
                   "/api/users", "/api");

    expectLocation(router, server,
                   "/unknown", "/");

    // TEST GROUP 4: Case sensitivity.

    expectLocation(router, server,
                   "/API/users", "/");

    // TEST GROUP 5: No matching location.

    ServerConfig withoutFallback;

    addLocation(withoutFallback, "/api");

    expectLocation(router, withoutFallback,
                   "/api/users", "/api");

    expectNoLocation(router, withoutFallback,
                     "/unknown");

    ServerConfig emptyServer;

    expectNoLocation(router, emptyServer,
                     "/anything");

    // TEST GROUP 6: Trailing slash.

    ServerConfig trailingSlashServer;

    addLocation(trailingSlashServer, "/");
    addLocation(trailingSlashServer, "/docs/");

    expectLocation(router, trailingSlashServer,
                   "/docs/", "/docs/");

    expectLocation(router, trailingSlashServer,
                   "/docs/chapter1", "/docs/");

    expectLocation(router, trailingSlashServer,
                   "/docs", "/");

    // TEST GROUP 7: Location declaration order.

    ServerConfig differentOrder;

    addLocation(differentOrder, "/images/icons");
    addLocation(differentOrder, "/images");
    addLocation(differentOrder, "/");

    expectLocation(router, differentOrder,
                   "/images/icons/logo.svg",
                   "/images/icons");

    // TEST GROUP 8: Empty location path.

    ServerConfig invalidLocationServer;

    addLocation(invalidLocationServer, "");
    addLocation(invalidLocationServer, "/");

    expectLocation(router, invalidLocationServer,
                   "/example", "/");

    std::cout << "PASS: " << tests
              << " assertions" << std::endl;

    return (EXIT_SUCCESS);
}