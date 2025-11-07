///////////////////////////////////////////////////////////////////////////////////
//                                                                               //
// ARCADECONTROLLER: Spinner + 6 Buttons (Production Ready)                      //
// Pinout: Spinner (2, 3), Buttons (4, 5, 6, 7, 10, 15)                          //
//                                                                               //
///////////////////////////////////////////////////////////////////////////////////

#include <Mouse.h>
#include <Keyboard.h> 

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
long debounceDelay = 50; 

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
    Keyboard.begin(); 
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
                    // *** ACTION FOR BUTTON PRESSED ***
                    if (i == 0) {
                        Mouse.press(MOUSE_LEFT);     // Button 1 (Pin 4) - Left Click
                    } else if (i == 1) {
                        Mouse.press(MOUSE_RIGHT);    // Button 2 (Pin 5) - Right Click
                    } else if (i == 2) {
                        Keyboard.press('a');         // Button 3 (Pin 6) - REPLACE 'a'
                    } else if (i == 3) {
                        Keyboard.press('b');         // Button 4 (Pin 7) - REPLACE 'b'
                    } else if (i == 4) {
                        Keyboard.press('e');         // Button 5 (Pin 10) - REPLACE 'e'
                    } else if (i == 5) {
                        Keyboard.press('f');         // Button 6 (Pin 15/A1) - REPLACE 'f'
                    }
                } 
                else {
                    // *** ACTION FOR BUTTON RELEASED ***
                    if (i == 0) Mouse.release(MOUSE_LEFT);
                    else if (i == 1) Mouse.release(MOUSE_RIGHT);
                    else if (i == 2) Keyboard.release('a');     // Button 3 (Pin 6) - REPLACE 'a'
                    else if (i == 3) Keyboard.release('b');     // Button 4 (Pin 7) - REPLACE 'b'
                    else if (i == 4) Keyboard.release('e');     // Button 5 (Pin 10) - REPLACE 'e'
                    else if (i == 5) Keyboard.release('f');     // Button 6 (Pin 15/A1) - REPLACE 'f'
                }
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
