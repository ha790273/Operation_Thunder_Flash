#include "main.h"
#include "pros/llemu.hpp"
#include "pros/rtos.hpp"
#include <cstdint>
#include <string>
#include "pros/adi.hpp"


// Custom header files
#include "pros/screen.h"
#include "pros/screen.hpp"
#include "robotConfigs.h"
#include "motorTemp.hpp"
#include "coloursVision.h" // IWYU pragma: keep










// Autonomous paths
ASSET(BlueAlliance_txt);


pros::Controller master(pros::E_CONTROLLER_MASTER);



// Speed Variables 
const int MaxSpeed = 127;
const int HalfSpeed = 64;
const int Stop = 0;
const int LIFT_SPEED = 110;




// Time Limits for auton 15s period and 1:45 for driver control
const uint32_t DRIVER_TIME_LIMIT_MS = 105000; // 1 minute and 45 seconds in milliseconds
const uint32_t AUTON_TIME_LIMIT_MS = 15000; // 15 seconds in milliseconds


// Your preset lift heights (usable in both autonomous and opcontrol)
const int liftHeights[9] = {150, 300, 450, 600, 750, 900, 1050, 1200, 1350};


//Pneumatics
pros::adi::DigitalOut wing('A');


// Motor Temperatures
MotorMonitor MotorTemps;



void on_center_button() {
    static bool pressed = false;
    pressed = !pressed;
    if (pressed) {
        pros::screen::print(pros::E_TEXT_LARGE, 2, "I was pressed!");
    } else {
        pros::screen::print(pros::E_TEXT_LARGE, 2, "             ");
    }
}


void initialize() {
    
    // Lift settings
    CascadeLeft.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
    CascadeRight.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
    CascadeLeft.set_zero_position(0);
    CascadeRight.set_zero_position(0);
    wing.set_value(false);

    pros::delay(50);

    chassis.calibrate(); // calibrate sensors

    
    pros::Task screen_task([&]() {
        while (true) {
            // print robot location to the brain screen
            pros::screen::print(pros::E_TEXT_MEDIUM, 0, "X: %f", chassis.getPose().x); // x
            pros::screen::print(pros::E_TEXT_MEDIUM, 1, "Y: %f", chassis.getPose().y); // y
            pros::screen::print(pros::E_TEXT_MEDIUM, 2, "Theta: %f", chassis.getPose().theta); // heading
            // Drivetrain motor temperatures
            pros::screen::print(pros::E_TEXT_MEDIUM, 4, "LeftBackTemp: %s C",
                std::to_string(MotorTemps.leftBackTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 5, "LeftFrontTemp: %s C",
                std::to_string(MotorTemps.leftFrontTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 6, "RightBackTemp: %s C",
                std::to_string(MotorTemps.rightBackTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 7, "RightFrontTemp: %s C",
                std::to_string(MotorTemps.rightFrontTemp).c_str());
            
            // delay to save resources

            pros::delay(25);
        }
    });
    
    
  
    
}

/*
    while (true) { // infinite loop
        // print measurements from the adi encoder
        pros::screen::print(pros::E_TEXT_MEDIUM,0, "Vertical Sensor: %i", vertical_sensor.get_position());
        // print measurements from the rotation sensor
        pros::screen::print(pros::E_TEXT_MEDIUM,1, "Horizontal Sensor: %i", horizontal_sensor.get_position());
        pros::delay(10); // delay to save resources. DO NOT REMOVE
    }



    
*/



/*
void initialize() {
    pros::delay(50);  
    chassis.calibrate(false); // calibrate sensors
    
    // print position to brain screen
    pros::Task screen_task([&]() {
        while (true) {
            // print robot location to the brain screen
            pros::screen::print(pros::E_TEXT_MEDIUM, 0, "X: %f", chassis.getPose().x); // x
            pros::screen::print(pros::E_TEXT_MEDIUM, 1, "Y: %f", chassis.getPose().y); // y
            pros::screen::print(pros::E_TEXT_MEDIUM, 2, "Theta: %f", chassis.getPose().theta); // heading
            // Drivetrain motor temperatures
            pros::screen::print(pros::E_TEXT_MEDIUM, 4, "LeftBackTemp: %s F",
                std::to_string(MotorTemps.leftBackTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 5, "LeftFrontTemp: %s F",
                std::to_string(MotorTemps.leftFrontTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 6, "RightBackTemp: %s F",
                std::to_string(MotorTemps.rightBackTemp).c_str());

            pros::screen::print(pros::E_TEXT_MEDIUM, 7, "RightFrontTemp: %s F",
                std::to_string(MotorTemps.rightFrontTemp).c_str());
            
            // delay to save resources

            pros::delay(20);
        }
    });
}
*/




void disabled(){}




void competition_initialize() {}





void autonomous() {
    chassis.setPose(0, 0, 0);

    chassis.moveToPoint(0, 0, 2000);
    chassis.moveToPoint(-44.523, 12.333, 2000);
    chassis.moveToPoint(-24.038, 17.14, 2000);
    chassis.moveToPoint(-22.784, 34.699, 2000);
    chassis.moveToPoint(-42.642, 39.925, 2000);

    // Example Lucas's preset heights in auton:
    // CascadeLeft.move_absolute(liftHeights[2], LIFT_SPEED);
    // CascadeRight.move_absolute(liftHeights[2], LIFT_SPEED);

}



void opcontrol() {
    int activeTargetEncoder = 0;
    int currentPresetIndex = -1; // -1 means at bottom/home (0)
    

    while (true) {

        // driving
        int leftY = master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
        int rightX = master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
        chassis.arcade(-leftY, rightX, false, 0.5);

        // Motor temps
        MotorTemps.update();

        // Tap X to step up to the next preset height
        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) {
            currentPresetIndex++;
            if (currentPresetIndex > 8) currentPresetIndex = 8; // Cap at highest preset
            activeTargetEncoder = liftHeights[currentPresetIndex];
        }

        // Tap B to send the lift back down to the bottom (0)
        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
            currentPresetIndex = -1;
            activeTargetEncoder = 0;
        }

        // Cascade Lift: Manual control on R1/R2, otherwise holds target preset
        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
            CascadeLeft.move(LIFT_SPEED);
            CascadeRight.move(LIFT_SPEED);
            activeTargetEncoder = CascadeLeft.get_position();
        }
        else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
            CascadeLeft.move(-LIFT_SPEED);
            CascadeRight.move(-LIFT_SPEED);
            activeTargetEncoder = CascadeLeft.get_position();
        }
        else {
            CascadeLeft.move_absolute(activeTargetEncoder, LIFT_SPEED);
            CascadeRight.move_absolute(activeTargetEncoder, LIFT_SPEED);
        }


        // Vincent's intake controls
        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
            intake.move(MaxSpeed);
        }
        else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
            intake.move(-MaxSpeed);
        }
        else {
            intake.move(Stop);
        }
        
        pros::delay(25); // delay to save resources

  
    } 


}   