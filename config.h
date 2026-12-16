#ifndef CONFIG_H
#define CONFIG_H
// This is where we define some macros and stuff
#define ENCA 15
#define ENCB 14
#define SERVO_PIN 18

#define ALIGNMENT_THRESH 0.4
#define MAST_FULL -8000

// why not declared as consts? or macros?
//all motor pin numbers -- not really needed..?
int scanner_servo_pin = 12;
int B_in1_motor2 = 11;
int B_in2_motor2 = 13;
int A_in1_motor1 = 18;
int A_in2_motor1 = 16;
int motor_controller_nSleep = 19;
int motor_controller_nFault = 22;


//constants for logic of the program
int num_photos_to_take = 5;
int min_oriented_angle = 0;
int max_oriented_angle = 0;

// HELPER CODE AND FUNCTIONS ======================================================

enum flight_state 
{
    PREFLIGHT,
    INFLIGHT,
    LANDED,
    SHUTDOWN
};


#endif
