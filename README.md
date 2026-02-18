# FroggerResurrection Project
FroggerResurrection is a team-created academic project: a game developed in C on Linux, specifically designed to be compiled and executed in a Linux environment.

In the game, a frog must cross a river by jumping over crocodiles, with the objective of closing all the dens.

Two different versions of the game have been implemented: a **process-based version** and a **thread-based version**.

### How to Run the Game (Linux Only)
To execute the game, follow these steps:
1. Open a terminal on Linux.
2. Navigate to the folder `FroggerResurrection_englishVersion`.
3. Enter one of the following subfolders, depending on the version you want to run:
* `processesVersion` for the process-based implementation;
* `threadVersion` for the thread-based implementation.
4. Once inside the chosen folder, compile the project by running:
   ```
   make
   ```
5. After successful compilation, start the game with:
   ```
   ./gioco.out
   ```

Make sure you are using a Linux system, as the project was developed and tested specifically for Linux environments.
