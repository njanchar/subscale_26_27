// STAGES OF TESTING FUNCTIONALITY

// Stage 1: Sensors awake and start -> LSM6, BMP, and then ICM
// ICM electronics are fd right now gotta fix that
// Stage 2: Motor twitch test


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
    
    if (bmp581_init(i2c1, BMP581_I2C_ADDR) < 0)
    {
        fprintf(stderr, "Failed to initialize BMP581 sensor\n");
        close(i2c1);
        return -1;
    }    
    
    if (lsm6dsv16x_init(&imu, i2c1, LSM6DSV16X_I2C_ADDR) < 0) {
        fprintf(stderr, "Failed to initialize LSM6DSV16X\n");
        close(i2c1);
        return -1;
    }

    
    if (icm20948_init(i2c1, ICM20948_I2C_ADDR_PRIMARY) < 0)
    {
        fprintf(stderr, "Failed to initialize ICM-20948 IMU\n");
        close(i2c1);
        return -1;
    }
    

    drv8848Init();

    softPwmCreate(SERVO_PIN, 0, 200);
    softPwmWrite(SERVO_PIN, 5);
    printf("5ms\n");
    delay(2000);
    softPwmWrite(SERVO_PIN, 0);
    printf("Servo stopped \n");
    delay(2000);
    softPwmWrite(SERVO_PIN, 25);
    printf("25ms\n");
    delay(2000);

    // Run mast forward backward, then run alignment forward backward

    // Set up encoder
    pinMode(ENCA, INPUT);
    pinMode(ENCB, INPUT);
    pullUpDnControl(ENCA, PUD_UP);
    pullUpDnControl(ENCB, PUD_UP);
    wiringPiISR(ENCA, INT_EDGE_BOTH, &countPulseA);
    wiringPiISR(ENCB, INT_EDGE_BOTH, &countPulseB);
    uint64_t startTime = milli(&ts);

    M1fwd(1023);
    printf("M1 forward\n");
    while(milli(&ts)-startTime < 3000){}
    startTime = milli(&ts);
    M1rev(1023);
    printf("M1 reverse\n");
    while(milli(&ts)-startTime < 3000){}
    M1off();
    M2fwd(1023);
    printf("M2 forward\n");
    startTime = milli(&ts);
    while(milli(&ts)-startTime < 3000){}
    startTime = milli(&ts);
    printf("Count: %lld", (int64_t)ticks.load(std::memory_order_relaxed));
    M2rev(1023);
    printf("M2 reverse\n");
    while(milli(&ts)-startTime < 3000){}
    startTime = milli(&ts);
    printf("Count: %lld", (int64_t)ticks.load(std::memory_order_relaxed));
    M1off();
    M2off();
    offMotors();
    
    // LOOP ====================================================
    while(1)
    {
        
        if (bmp581_read_sensor(i2c1, BMP581_I2C_ADDR, &bmp_data) == 0)
        {
            printf("Temperature: %.2f °C | Pressure: %.2f Pa (%.2f hPa)\n",
                   bmp_data.temperature_c,
                   bmp_data.pressure_pa,
                   bmp_data.pressure_pa / 100.0f);
        }
        

        bool xl_ready = false, gy_ready = false;

        // Proceed only if the status read succeeds and both sensors have fresh samples
        if (lsm6dsv16x_data_ready(&imu, &xl_ready, &gy_ready) == 0 && (xl_ready && gy_ready)) 
        {
            if (lsm6dsv16x_read_all(&imu, &lsm_data) == 0) 
            {
                printf("Accel [g]: X=%+.3f Y=%+.3f Z=%+.3f | "
                       "Gyro [dps]: X=%+.2f Y=%+.2f Z=%+.2f\n",
                       lsm_data.accel_g[0], lsm_data.accel_g[1], lsm_data.accel_g[2],
                       lsm_data.gyro_dps[0], lsm_data.gyro_dps[1], lsm_data.gyro_dps[2]);
            }
        }
        
        if (icm20948_read_accel_gyro(i2c1, ICM20948_I2C_ADDR_PRIMARY, &icm_data) == 0)
        {
            printf("Accel [g]: X=%.2f Y=%.2f Z=%.2f | Gyro [dps]: X=%.2f Y=%.2f Z=%.2f\n",
                   icm_data.accel_x_g, icm_data.accel_y_g, icm_data.accel_z_g,
                   icm_data.gyro_x_dps, icm_data.gyro_y_dps, icm_data.gyro_z_dps);
        }
        if(icm20948_read_mag(i2c1, ICM20948_I2C_ADDR_MAG, &icm_mag_data) == 0)
        {
			printf("Magnetometer: X=%.2f Y=%.2f Z=%.2f \n",
                   icm_mag_data.x_mag, icm_mag_data.y_mag, icm_mag_data.z_mag);
		}
        

        usleep(1000000); // Sleep for one second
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
