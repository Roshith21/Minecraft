### COSC2804 – Assignment 3 (Task B)

**How to Run**

**1. Build the program**

```
make
```

or manually:

```
g++ -Wall -Werror -std=c++17 -O -g -I./mcpp/include -o gen-village main.cpp taskb.cpp -L./mcpp/lib -lmcpp
```

**2. Run in offline test mode (for marking)**

```
./gen-village --offline --testmode
```

This runs without Minecraft and prints the fixed test output used for marking.

**3. Run with Minecraft (live mode)**

```
./gen-village --testmode
```

Make sure your Minecraft server (with mcpp/ELCI) is running on **localhost :4711**.

**4. Expected output (offline test)**

```
FOUND_PLOTS 1
SIM_ROOMS 4
TASKB_DONE
```

That’s all that’s needed to compile and run Task B.
