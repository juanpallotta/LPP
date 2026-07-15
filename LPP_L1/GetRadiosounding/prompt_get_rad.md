
# Agent task:
1. Read `get_UWyoming_snd.py` and understand how it works. Discard the others versions like `get_UWyoming_snd_ORIGINAL.py`, `get_UWyoming_snd_sil.py`.
2. Identify the issue: it only retrieves data for *one* station and *one* date range.
3. Write the modified/new script(s) to implement this enhanced functionality.
4. Create the requirements.txt file and write a brief documentation with clear usage examples. Name it README.md. Make a Linux script file to execute the installation of the dependencies.
5. The installation and the execution must create and use a Python virtual environment (venv).
6. Update the file `Airports_with_ACARS_Soundings.dat`.

# Output file
1. The `get_UWyoming_snd.py` script must create an output file with only the columns related to the heigh, temperature and pressure (in this mentioned order).

# Another feature

1. In the [get_UWyoming_snd.py](file;vscode-remote://wsl%2Bubuntu/home/juan/LPP/LPP_L1/GetRadiosounding/get_UWyoming_snd.py) python sctipt, and it is related on how the station id is selected.
Now, the station id is passed with the argument '-s' or a file whit all the sation id to download. Also, the region is passed with the argument '-r'.
2. Now, you need to write another feature of [get_UWyoming_snd.py](file;vscode-remote://wsl%2Bubuntu/home/juan/LPP/LPP_L1/GetRadiosounding/get_UWyoming_snd.py) to receive the argument named '-lat_long_lidar' and follow this argument, the latitude and longitude sepparated by a space. E.g. '-lat_long_lidar -023.6 -046.7'. If this parameter 'lat_long' is passed, no station id, file with the station id (-f), or '-r' region, will be used. The station selected will be the nearest to the 'lat_long_lidar' coordinates. Use the file [Airports_with_ACARS_Soundings.dat](file;vscode-remote://wsl%2Bubuntu/home/juan/LPP/LPP_L1/GetRadiosounding/Airports_with_ACARS_Soundings.dat) to find the nearest station to the 'lat_long_lidar' coordinates passed as argument.
3. Once the nearest radiosounding station is located, shows its name and how far (in km) from the lidar station coordinates it is.

add this feature for the option '-lat_long_lidar': if the nearest radiosonde station throws an error ang coulnt be donwloaded, try the second nearest one.