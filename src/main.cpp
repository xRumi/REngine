#include "core/logger.hpp"

int main() {
    Logger logger;

    logger.fatal("This is fatal message");
    logger.debug("This is debug message");

    return 0;
}