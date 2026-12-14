// STAGES OF TESTING FUNCTIONALITY

// Stage 1: Sensors awake and start


// BEGIN CODE ======================================================

// Include system libraries ========================================
#include <signal.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

// Include custom libraries ========================================
#include "config.h"

// Declare variables ===============================================
void INThandler(int); // Handler for control C on this script

int main(void)
{
    signal(SIGINT, INThandler); // Init control c behavior






    while(1)
    {
            // looping code goes here
    }

}


void  INThandler(int sig)
{
    // PUT THINGS TO BE SHUT DOWN HERE
    (void)sig; // Get the compiler to shut up about about unused parameter
    printf("Shutting down");
    exit(0);
}
