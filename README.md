# WashYourRice
This is a horror game made in Unreal Engine 5 that incorporates elements from games such as Welcome to the Game 2, Five Nights at Freddy's 4, as well as taking some inspiration in setting from games from the Silent Hill franchise.
You are a student who forgot to wash your rice when making a meal for an all nighter. Out of nowhere, creepy enemies subject you to a nightmare because they had been watching you for a while and were upset at how negligent you were for your own health. You have to solve countless puzzles at your computer and in your room to progress and escape the nightmare.
Try to survive the night!

- Initial Concepts: https://github.com/SCCapstone/WashYourRice/wiki/Design
- Website: https://sccapstone.github.io/WashYourRice/

# External Requirements
### For accessing the project directly in-engine and inspecting code / assets
- Install [Unreal Engine 5.6.1](https://www.unrealengine.com/en-US/download)
- Install [Rider](https://www.jetbrains.com/rider/download/?section=linux)
- Windows 11
### For playing the game from a packaged release
- None! You just need to have a way to unzip a zip file.

# Set-up / Running
## In Terminal / Development access- You can do this directly on your own terminal, however, doing this in Rider is *heavily* recommended.
```
git clone https://github.com/SCCapstone/WashYourRice.git
cd WashYourRice

// git lfs only necessary once we start uploading assets, as of 10/24/2025 this step is unnecessary.
git lfs install
git lfs pull
git lfs track "*.uasset" "*.umap" "*.wav" "*.png" "*.jpg" "*.tga" "*.psd" "*.uplugin" "*.uproject"
git add .gitattributes
```
- Access directory -> Right click the .uproject file -> Generate visual studio project files (this is fine even if you are not using visual studio) -> Open the .uproject file inside of Unreal Engine 5 to access the project, otherwise you can open the .uproject / .sln file inside of your IDE. For accessing the entire project's contents properly, it is recommended that you simply open the repository directory in your IDE rather than just the .sln or .uproject file.
- Once the project is open in Unreal Engine 5, press Tab to open the assets drawer, select the Maps folder, and select "TitleScreen".
- After this level is loaded, simply press the green play button at the top.
- Note: As development progresses, this section will change and some of these steps may change and will be updated accordingly.

## From .zip Folder (Release Build)
- Note: This is not the same as downloading the .zip for the repository. The .zip folder mentioned here would be from the Release sidebar once we upload a working release / testable release.
- Unzip the folder and then simply open the .exe file. Make sure the other contents remain in the same directory, but other than that there is no extra set up to get the game running.

# Deployment
- For individual deployment, you can simply open the .uproject file in Unreal Engine 5 and select the Package option to choose between development / shipping / etc. builds. This will take a bit, but will provide you with a zip file containing a runnable exe which is exactly what will be used to upload releases.

# Testing
### Basic Info
- Using the Unreal Engine Automation Testing framework, we can do unit testing as well as functional and behavioral testing.
- *Unit Testing*: Access Source/WashYourRice/Tests/ using the Spec/Misc framework tab inside of Unreal Engine 5.
- *Functional Testing*: Use UFunctionalTest actors for map specific tests under /Content/Tests/
- For inspection using development builds, you can implement functions such as IMPLEMENT_SIMPLE_AUTOMATION_TEST or IMPLEMENT_COMPLEX_AUTOMATION_TEST to set up specific tests that aren't already present. There is also a plugin called "Functional Testing Plugin" that you can search in the plugin marketplace, which our team will also be using.
### General Guide
- NOTE: To actually do these in UE5, do not download the binary release, download the packaged zip from the main repo and then access it in Rider. You will need UE5 installed to do these tests.
- Unit Tests Location: Source/poc/Private/Tests/*Unit*.spec.cpp
- Behavior Tests Location: Source/poc/Private/Tests/*Behavior*.spec.cpp
- Inside of Unreal Engine and after opening the .uproject file, you will see tabs at the top. Click Tools -> Session Frontend -> Automation.
- In the search bar, type POC. for all, or do POC.Unit / POC.Behavior for specific tests.
- Check the boxes on the tests you want to run, and then click the white play button at top of the window. You can also edit how many runs are done as well. After pressing play, it will open an output log documenting success / failure.

# How to Play
### Basic Controls
- Camera Movement: WASD to turn your view in any cardinal direction. Use the mouse to look around in a fixed cone FOV.
- Player Movement: Click on an interactable zone to run to it. These zones are highlighted with green wireframe cubes. Click inside that cube to move to it.
- Inventory: Press I -- you can combine items from a list to craft other ones.
- Pause: Press ESC
- Debug: N -- various options are available. God mode will prevent enemies from attacking, they can only spawn. Sanity will not drain either.
- Flashlight: Press F -- you can only use this once you have combined a Broken Flashlight and a Battery (which is obtained from the first puzzle of Night 1)

### Game Loop
On the title screen, press New Game to then be prompted to select either the Tutorial, or a difficulty. Difficulties will affect enemy spawn rates and how harshly they punish you. Each night is roughly 6 minutes long, and you must figure out how to survive the night. Upon loading in, you will notice a timer counting the time from 12 AM to 6 AM. You have a sanity bar which will drain slowly over time. If it reaches 0, you must rest at the bed in order to regain sanity. You need sanity to avoid hallucinations as well as to have the ability to interact with the computer, which is where you will solve puzzles to pass the night. Each puzzle on the computer will give you a 4 bit binary string once you complete it. Incorrect answers will drain your sanity. Combine all the strings in order on the homescreen of the computer to complete the night. If you hit 6 AM without solving the code, you fail. On Night 3, the combined code will give you a rice bowl in which you can use on the door in your room to escape and win the game.

To skip puzzles and nights, simply press the BYPASS button.

### Puzzles and Enemies
- Computer: Once you are at the computer, press E to open it and you can navigate the files to get to puzzle files which have different solutions. You can press the BYPASS button to auto complete the puzzle if you are a tester.
- RADAR (Enemy 1): This enemy will spawn at different times depending on the night. It spawns earlier than the Jumpscare enemy. It'll play a sound when it spawns, which sounds like a robotic crackle. To avoid this enemy's attack, you must shine your flashlight at it for 2-3 seconds and it will run away. If you do not do this within 10 seconds of it spawning, it will attack you and will showcase randomly generated / garbling binary strings and you must adjust the frequency by pulling the slider left and right to slow down the garbling string until it's frozen, where you will then see a short binary string in red that you must enter. To skip, enter BYPASS
- JUMPSCARE (Enemy 2): This enemy spawns later than the RADAR enemy. Similarly, it will play a sound when it spawns to notify you of its arrival. It is also despawned the same way, by holding the flashlight over it for 2-3 seconds. After a few seconds of spawning, it will slowly move towards you. If this enemy reaches you before you despawn it, it will play a jumpscare and drain 20% sanity.
- STALKER (Enemy 3): This enemy will spawn on Night 2 and beyond. After a certain time, you will hear glass breaking. By this point, you will likely have gotten the "Boards" item from Puzzle 1 of Night 2. Use this item to board up the window! You have 15 seconds after the glass breaks to repair the window or else this enemy will enter the room and kill you instantly.
- Bed: Once at the bed, simply press E and you will regenerate sanity. Enemies cannot attack you when you are sleeping but if they randomly try to spawn during your rest, they will queue to spawn immediately after you wake up.
- If you stay at the computer for 2 minutes or more, you have to pick up 3 bowls of rice around the room or you lose.

# Authors
- Bryce Klein: biklein@email.sc.edu
- Idonna Collins: icollins@email.sc.edu
- Allan Paiz: apaiz@email.sc.edu
- Hernan Garcia: hg30@email.sc.edu
- Nathan Douangkesone: nathansd@email.sc.edu

# Legal
- **Code License**: MIT, see [`LICENSE`](https://github.com/SCCapstone/WashYourRice/blob/main/LICENSE.md)  
- **Assets License**: CC BY-NC-SA, see [`ASSETS-LICENSE`](https://github.com/SCCapstone/WashYourRice/blob/main/ASSETS-LICENSE.md) 
- **Third-party licenses & attributions:** see [`LICENSES.md`](https://github.com/SCCapstone/WashYourRice/blob/main/LICENSES.md)  
- **UE5 Marketplace Assets**: governed by Unreal Engine's marketplace EULA
- **WashYourRice EULA**: see ['EULA.txt'](https://github.com/SCCapstone/WashYourRice/blob/main/EULA.txt)
- **WashYourRice Credits**: see ['CREDITS.txt'](https://github.com/SCCapstone/WashYourRice/blob/main/CREDITS.txt)

