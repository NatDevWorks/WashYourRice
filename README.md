# WashYourRice
This is a horror game made in Unreal Engine 5 that incorporates elements from games such as Welcome to the Game 2, Five Nights at Freddy's 4, as well as taking some inspiration in setting from games from the Silent Hill franchise.
You are a student who is stuck under a contract signed with your life by an evil entity and are being scrutinized in your home as you study by this entity and its companions. In the midst of struggling to study, you are also being thrown challenges by the entity as you try to fight to maintain your sanity. As you progress through the night, the world seems to start spinning around you and hallucinations become common-place. 

Try to survive the night!

Initial Concepts: https://github.com/SCCapstone/WashYourRice/wiki/Design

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
- Once the project is open in Unreal Engine 5, press Tab to open the assets drawer, select the Maps folder, and select "MainMap".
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
- Unit Tests Location: Source/poc/Private/Tests/*Unit*.spec.cpp
- Behavior Tests Location: Source/poc/Private/Tests/*Behavior*.spec.cpp
- Inside of Unreal Engine and after opening the .uproject file, you will see tabs at the top. Click Tools -> Session Frontend -> Automation.
- In the search bar, type POC. for all, or do POC.Unit / POC.Behavior for specific tests.
- Check the boxes on the tests you want to run, and then click the white play button at top of the window. You can also edit how many runs are done as well. After pressing play, it will open an output log documenting success / failure.

# How to Play
### Basic Controls
- Camera Movement: WASD to turn your view in any cardinal direction. Use the mouse to look around in a fixed cone FOV.
- Player Movement: Click on an interactable zone to run to it. Currently, this encompasses anything on the map such as a cube, sphere, etc.

### Puzzles
- Computer: Once you are at the computer, which is currently the cube, press E to open it and you can navigate the files to get to a .cpp puzzle in which you must fill in the correct code / answer. Press exit to leave the computer UI. To skip a puzzle, enter BYPASS
- RADAR (Enemy 1): This enemy's placeholder model is a stretched elliptical sphere. Press E to interact with it and start the puzzle. It'll play a sound, and will showcase randomly generated / garbling binary strings and you must adjust the frequency by pulling the slider left and right to slow down the garbling string until it's frozen, where you will then see a short binary string in red that you must enter. To skip, enter BYPASS

### Items
- To get an item, run up to any sphere you see and press E on it. From there, you can see what it is by pressing I and opening the inventory. Depending on the item, you can combine different items to make new ones.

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

