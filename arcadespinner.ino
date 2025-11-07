///////////////////////////////////////////////////////////////////////////////////
//                                                                               //
// ARCADECONTROLLER: Spinner + 6 Buttons (Production Ready)                      //
// Pinout: Spinner (2, 3), Buttons (4, 5, 6, 7, 10, 15)                          //
//                                                                               //
///////////////////////////////////////////////////////////////////////////////////

#include <Mouse.h>
#include <Joystick.h> // MHeironimus Joystick library required

// Define the Joystick object (6 buttons, no axes, to avoid conflict with Mouse.move)
Joystick_ Joystick(
  0x04,        // HID Report ID 
  JOYSTICK_TYPE_GAMEPAD, 
  6,           // Button Count: 6
  0,           // Hat Switch Count
  false, false, false, // Axes set to false
  false, false, false, 
  false, false, false, false
);
// --- SPINNER PINS ---
#define Spin_A 2 
#define Spin_B 3 

volatile int encoderPos = 0; 
int delta_x = 0; 
volatile byte AB_Pins = 0; 
volatile int scale = 1; 

byte D2D3Mask = 0b00000011;

unsigned long start_ms; 
unsigned long current_ms; 

void doEncoderRising_A(); 

// ===============================================
// ** 6 BUTTON DEFINITIONS (Confirmed Pins) **
// ===============================================
const int BUTTON_1_PIN = 4;
const int BUTTON_2_PIN = 5;
const int BUTTON_3_PIN = 6;
const int BUTTON_4_PIN = 7;
const int BUTTON_5_PIN = 10;
const int BUTTON_6_PIN = 15; // A1

// State variables and pins array
int buttonState[6] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH}; 
int lastButtonState[6] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH};
const int buttonPins[6] = {BUTTON_1_PIN, BUTTON_2_PIN, BUTTON_3_PIN, BUTTON_4_PIN, BUTTON_5_PIN, BUTTON_6_PIN};

// Debouncing timing
long lastDebounceTime = 0; 
long debounceDelay = 1; 

///////////////////////////////////////////////////////////////////////////////////
// Setup
///////////////////////////////////////////////////////////////////////////////////
void setup()
{
    // --- SPINNER SETUP ---
    pinMode(Spin_A, INPUT_PULLUP); 
    pinMode(Spin_B, INPUT_PULLUP); 
    // Attach interrupt for the spinner (only needs one pin if using the method below)
    attachInterrupt(digitalPinToInterrupt(Spin_A), doEncoderRising_A, RISING); 

    // --- BUTTON SETUP ---
    for (int i = 0; i < 6; i++) {
        pinMode(buttonPins[i], INPUT_PULLUP);
    }

    start_ms=millis();
    // Initialize USB peripherals
    Mouse.begin(); 
    Joystick.begin(); 
}


///////////////////////////////////////////////////////////////////////////////////
// Main Program Loop
///////////////////////////////////////////////////////////////////////////////////
void loop()
{
    // --- SPINNER LOGIC ---
    current_ms=millis(); 
    if (current_ms - start_ms >= 10) 
    {
        scale = 1; // Scale is hard-coded to 1
        
        noInterrupts(); 
        delta_x = encoderPos; 
        encoderPos = encoderPos%scale; 
        interrupts(); 

        Mouse.move(delta_x/scale, 0, 0); 
        start_ms=current_ms;
    }
    
    // ===================================
    // --- 6 BUTTON LOGIC (WITH DEBOUNCING) ---
    // ===================================
    
    bool stateChanged = false;
    int currentReadings[6];

    for (int i = 0; i < 6; i++) {
        currentReadings[i] = digitalRead(buttonPins[i]);
        if (currentReadings[i] != lastButtonState[i]) {
            stateChanged = true;
        }
    }

    if (stateChanged) {
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > debounceDelay) {
      
        for (int i = 0; i < 6; i++) {
            int reading = currentReadings[i];

            if (reading != buttonState[i]) {
                buttonState[i] = reading; 

                if (buttonState[i] == LOW) {
                    // *** ACTION FOR BUTTON PRESSED: USE JOYSTICK ***
                    Joystick.setButton(i, true); 
                } 
                else {
                    // *** ACTION FOR BUTTON RELEASED: USE JOYSTICK ***
                    Joystick.setButton(i, false);
                }
                // Joystick.sendReport() REMOVED to fix compilation error.
            }
        }
    }

    // Save current readings for the next loop
    for (int i = 0; i < 6; i++) {
        lastButtonState[i] = currentReadings[i];
    }
}

// ===================================
// --- INTERRUPT FUNCTION ---
// ===================================
// This handles the encoder movement and detects direction.
void doEncoderRising_A()
{
    noInterrupts(); 
    AB_Pins = PIND & D2D3Mask;
    // PIND: Port D contains Pins 0-4. D2D3Mask checks Pins 2 and 3.
    // If Pin 2 and Pin 3 are both HIGH (0b00000011), it's one direction.
    if (AB_Pins == D2D3Mask) 
    {
        encoderPos++;
    }
    else // Otherwise, it's the other direction.
    {
        encoderPos--;
    }
    interrupts(); 
}
