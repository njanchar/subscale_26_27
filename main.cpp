// STAGES OF TESTING FUNCTIONALITY

// Stage 1: Sensors awake and start -> LSM6, BMP, and then ICM
// ICM electronics are fd right now gotta fix that
// Stage 2: Motor twitch test
// Stage 3: Alignment to vertical
// Stage 4: Mast extension after alignment to vertical


// BEGIN CODE ======================================================

// Include system libraries ========================================
#include <signal.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <wiringPi.h>
#include <softPwm.h>
#include <atomic>

// Include custom libraries ========================================
extern "C" 
{
#include "config.h"
#include "i2c_driver.h"
#include "bmp581_lib.h"
#include "lsm6dsv16x.h"
#include "icm20948_lib.h"
#include "timer_driver.h"
#include "drv8848.h"
}

// Declare variables ===============================================
void INThandler(int); // Handler for control C on this script
bmp581_data_t bmp_data;
lsm6dsv16x_t imu;
lsm6dsv16x_data_t lsm_data;
icm20948_data_t icm_data;
icm20948_data_mag_t icm_mag_data;
int i2c1; // declare i2c handle variable
struct timespec ts;

// Encoder helper stuff, might be best suited in a header
volatile int count = 0;

std::atomic<int64_t> ticks{0};

void countPulseA() 
{
    if (digitalRead(ENCB) != digitalRead(ENCA)) {
        ticks.fetch_add(1, std::memory_order_relaxed);
    } else {
        ticks.fetch_sub(1, std::memory_order_relaxed);
    }
}

void countPulseB() 
{
    if (digitalRead(ENCB) == digitalRead(ENCA)) {
        ticks.fetch_add(1, std::memory_order_relaxed);
    } else {
        ticks.fetch_sub(1, std::memory_order_relaxed);
    }
}

int main(void)
{
    signal(SIGINT, INThandler); // Init control c behavior

    i2c1 = i2cInit("/dev/i2c-1");
    if(i2c1 < 0)
    {
        fprintf(stderr, "I2C init failed!\n");
        return -1;
    }
    /*
    if (bmp581_init(i2c1, BMP581_I2C_ADDR) < 0)
    {
        fprintf(stderr, "Failed to initialize BMP581 sensor\n");
        close(i2c1);
        return -1;
    }    
    */
    if (lsm6dsv16x_init(&imu, i2c1, LSM6DSV16X_I2C_ADDR) < 0) {
        fprintf(stderr, "Failed to initialize LSM6DSV16X\n");
        close(i2c1);
        return -1;
    }

    /*
    if (icm20948_init(i2c1, ICM20948_I2C_ADDR_PRIMARY) < 0)
    {
        fprintf(stderr, "Failed to initialize ICM-20948 IMU\n");
        close(i2c1);
        return -1;
    }
    */

    drv8848Init();

    softPwmCreate(SERVO_PIN, 0, 200);
    softPwmWrite(SERVO_PIN, 0);

    // Run mast forward backward, then run alignment forward backward

    // Set up encoder
    pinMode(ENCA, INPUT);
    pinMode(ENCB, INPUT);
    pullUpDnControl(ENCA, PUD_UP);
    pullUpDnControl(ENCB, PUD_UP);
    wiringPiISR(ENCA, INT_EDGE_BOTH, &countPulseA);
    wiringPiISR(ENCB, INT_EDGE_BOTH, &countPulseB);
    uint64_t startTime = milli(&ts);
    bool xl_ready = false, gy_ready = false;
    float accel_mag = 0.0;
    // LOOP ====================================================
    while(1)
    {
	if(state == PREFLIGHT)
	{
        if (lsm6dsv16x_data_ready(&imu, &xl_ready, &gy_ready) == 0 && (xl_ready && gy_ready)) 
        {
            if (lsm6dsv16x_read_all(&imu, &lsm_data) == 0) 
            {
            }
        }
        accel_mag = lsm_data.accel_g[0]*lsm_data.accel_g[0] + lsm_data.accel_g[1]*lsm_data.accel_g[1] + lsm_data.accel_g[2]* lsm_data.accel_g[2];
        if(accel_mag > (4*9.81)^2)
        {
            state = INFLIGHT;
            startTime = milli(&ts);
        }
        usleep(10000);
    }
    if(state == INFLIGHT)
    {
        if((milli(&ts)-startTime) > 1000*60*4)
        {
            state = LANDED;
        }
        usleep(10000);
    }
    if(state == LANDED)
    {
        if (lsm6dsv16x_data_ready(&imu, &xl_ready, &gy_ready) == 0 && (xl_ready && gy_ready)) 
        {
            if (lsm6dsv16x_read_all(&imu, &lsm_data) == 0) 
            {
            }
        }
        if(lsm_data.accel_g[2] > ALIGNMENT_THRESH)
        {
            M1rev(1023);
            M2off();
        }
        else if(lsm_data.accel_g[2] < -ALIGNMENT_THRESH)
        {
            M1fwd(1023);
            M2off();
        }
        else
        {
            M1off();
            M2off();
        }
    }
        // Proceed only if the status read succeeds and both sensors have fresh samples
        
        
        

        usleep(10000); // Sleep for ten milliseconds
    }

}


void  INThandler(int sig) 
{
    // PUT THINGS TO BE SHUT DOWN HERE
    (void)sig; // Get the compiler to shut up about about unused parameter
    close(i2c1); // close access to i2c port
    offMotors(); // Turn off motors
    printf("Shutting down\n");
    exit(0);
}
