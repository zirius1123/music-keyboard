
bool wasTouched[6] = {false};

constexpr int touchThreshold = 35000; // To be changed after figuring actual threshold
constexpr int touchKeys[5] = {1, 2, 3, 4, 5, 5};


void setup() {
  pinMode(44, INPUT_PULLUP);
  pinMode(43, INPUT_PULLUP); 
  pinMode(9, OUTPUT_PULLUP); 
  pinMode(10, OUTPUT_PULLUP); 
  pinMode(11, OUTPUT_PULLUP); 


  Serial.begin(115200); }

void loop() {
  for (i = 0, i<5, i++ ){
    uint32_t capa_Value = touchRead(touchPins[i]) ;
    bool isTouched = (capa_Value > touchThreshold);
    if (isTouched && !wasTouched[i]) {
      Serial.print("Key #");
      Serial.print(i + 1);
      Serial.println(" pressed")
    }
    wasTouched[i] = isTouched;
  }
  delay(30);
}
