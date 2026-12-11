[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.20753322.svg)](https://doi.org/10.5281/zenodo.20753322)

<p align="center">
  <img src="./Docs/Figures/LPP_logo.png" width="200" />
</p>

# Table of content: <!-- omit in toc -->

- [Credits \& contributions](#credits--contributions)
- [Introduction](#introduction)
- [Overall concept of the LPP tools](#overall-concept-of-the-lpp-tools)
  - [Basic concept on how to run LPP modules](#basic-concept-on-how-to-run-lpp-modules)
- [Installation](#installation)
- [Setting up the code](#setting-up-the-code)
  - [Installing dependencies](#installing-dependencies)
  - [Building the code](#building-the-code)
  - [Configuring and running LPP modules](#configuring-and-running-lpp-modules)
- [Product Data Level 0 Module: Converting raw lidar files in a single NetCDF file](#product-data-level-0-module-converting-raw-lidar-files-in-a-single-netcdf-file)
- [Product Data Level 1 Module: Lidar signals corrections and layer-mask](#product-data-level-1-module-lidar-signals-corrections-and-layer-mask)
- [Product Data Level 2 Module: Aerosol optical products](#product-data-level-2-module-aerosol-optical-products)
    - [AERONET data](#aeronet-data)
      - [Providing the AERONET data manually](#providing-the-aeronet-data-manually)
      - [Downloading AERONET data automatically](#downloading-aeronet-data-automatically)
    - [Lidar-AERONET synergy](#lidar-aeronet-synergy)
    - [How the lidar ratios (LR) are managed by LPP](#how-the-lidar-ratios-lr-are-managed-by-lpp)
- [Automatizing LPP](#automatizing-lpp)
- [LALINET NetCDF File Format](#lalinet-netcdf-file-format)
  - [NetCDF's File Produced for Data Level 0](#netcdfs-file-produced-for-data-level-0)
    - [Dimensions](#dimensions)
    - [Variables](#variables)
    - [Global attributes](#global-attributes)
  - [NetCDF's File Produced for Data Level 1](#netcdfs-file-produced-for-data-level-1)
    - [Dimensions](#dimensions-1)
    - [Variables](#variables-1)
      - [Group `Molecular_Data`](#group-molecular_data)
  - [NetCDF's File Produced for Data Level 2](#netcdfs-file-produced-for-data-level-2)
    - [Dimensions](#dimensions-2)
    - [Variables](#variables-2)
    - [Group Attributes](#group-attributes)
- [Using LPP in Windows 10/11 OS:](#using-lpp-in-windows-1011-os)
  - [Step 1: Install Windows Subsystem for Linux (WSL)](#step-1-install-windows-subsystem-for-linux-wsl)
  - [Step 2: Install Visual Studio Code](#step-2-install-visual-studio-code)
    - [On Windows](#on-windows)
  - [On Linux](#on-linux)
    - [For Debian/Ubuntu-based systems:](#for-debianubuntu-based-systems)
    - [For Red Hat/Fedora-based systems:](#for-red-hatfedora-based-systems)
    - [Manual Installation](#manual-installation)
    - [On macOS](#on-macos)
  - [Step 3: Install WSL extension in Visual Studio Code](#step-3-install-wsl-extension-in-visual-studio-code)
# Credits & contributions
The following people have contributed to the LPP project in various roles:
<u>**Juan Pallotta:**</u> Software development, methods, and algorithms. LPP tester and bug solver.\
<u>**Kenzo Yoshihara:**</u> LPP developer, tester & bug solver.\
<u>**Silvania Alves De Carvalho:**</u> LPP tester and bug solver. Comparison of LPP results against other platforms.\
<u>**Henrique Barbosa:**</u> Methods, algorithms and research supervisor. Dataset used for the testing.\
<u>**Joaquin Medina Puntero:**</u> Software development for automatic molecular profiles downloader. LPP tester and bug solver.\
<u>**Juan Luis Guerrero Rascado:**</u> Software development for automatic molecular profiles downloader. LPP tester and bug solver.\
<u>**Veronica Cheaz:**</u> Developer and tester for MacBook compatibility and the bulk data analysis script.\
<u>**Nicolas Neves de Oliveira:**</u> Software development for automatic AERONET downloader. LPP tester.\
<u>**Fabio Lopez:**</u> Methods, algorithms. Dataset used for the testing.\
<u>**Diego Arias:**</u> Methods and algorithms.\
<u>**Elena Montilla:**</u> LPP tester & bug solver.\
<u>**Ricardo Forno:**</u> LPP tester & bug solver.\
<u>**Alexandre Cacheffo:**</u> Reviewers for the research paper.  
<u>**Eduardo Landulfo:**</u> Reviewers for the research paper.  

# Introduction

The LPP is a collection of tools developed in C/C++ and Linux script, planned to handle all the steps of lidar analysis. In the present version of LPP, only elastic lidar signals are analyzed, but it is planned to manage depolarization and Raman signals in the future.  
LPP is comprised of 3 main modules: `lpp0`, `lpp1`, and `lpp2`, each one producing a different data level. The first module converts the raw lidar data files into a single NetCDF file, including detailed information about the instrument and acquisition setup (product data level 0 or L0 in short). The produced NetCDF file is then processed by the next module which applies the necessary corrections to the raw lidar signals and computes the layer-mask (product data level 1 or L1). The final step is the elastic retrieval of aerosol parameters (product data level 2 or L2), and for this first release of LPP, only elastic lidar signals are processed.  
The development of LPP is based on the existing analysis routines developed by individual LALINET groups and hence takes advantage of previous efforts for algorithm comparison within the scope of the LALINET network. The code presented in this repository was tested on Linux Ubuntu 24.04.5 LTS and GCC 13.3.0.

# Overall concept of the LPP tools

The Lidar Processing Pipeline (LPP) is formed by 3 completely independent modules, which communicate with each other using NetCDF files. Each one of these modules can be executed independently in a Linux command line following the basic rules described in this document. These 3 modules are part of the **LPP core** located in the folder `/LPP_core` of this repository.
These modules are:

* `lpp0`: Transforms all the raw lidar data files used for the run into a single NetCDF file. This output NetCDF file will contain the raw lidar signals and global information about the measurement. The sources files are located in the folder `LPP_core/LPP_L0` of this repository. This output is the L0 data level of LPP.
* `lpp1`: Receive the NetCDF file produced by `lpp0` and produce a new NetCDF defined as data level 1 (L1). The sources files are located in the folder `LPP_core/LPP_L1` of this repository. This L1 file contains the same information as the data level L0 and adds L1 products. These new data include corrected lidar files (like laser offset, bias correction, etc.), the layer-mask, temperature and pressure profiles, etc. Also, all the parameters used to produce this output are stored.
* `lpp2`: Receive the NetCDF file produced by `lpp1` and produce a new NetCDF file defined as data level 2 (L2). The sources files are located in the folder `LPP_core/LPP_L2` of this repository. This L2 file contains the same data as L0 and L1, adding the optical retrieval from one selected elastic channel. Also, all the parameters used to produce this output are stored.

The output files produced in stages 1 and 2 contain all the information of the previous stage. The new file generated in each module adds the new information of the stage under analysis in a NetCDF's sub-group called **L*x*_Data**, where **x** is the data level number.

In the next figure, an output file is inspected with the software Panoply (<https://www.giss.nasa.gov/tools/panoply/>), where is shown how the data added in the stages L1 and L2 is saved in NetCDF's sub-groups, while the L0 data is stored in the root of the NetCDF file.

![Panoply sub-group](./Docs/Figures/LPP_NetCDF_General_View.png)

In the next figure are shown the **L*1*_Data** and **L*2*_Data** sub-groups expanded, where its variables and attributes are shown:

![Panoply sub-group](./Docs/Figures/LPP_NetCDF_L1_L2.png)

The description of each variable and its dimensions are described later in this document (section [LALINET Data Type Format](#lalinet-netcdf-file-format)).

## Basic concept on how to run LPP modules

Each LPP module must be executed in a Linux terminal, following this convention:

<a name="run_module"></a>

```
$./lppx /Input_File_or_Folder/ /Output_File analysisParameters.conf
```

Where:

* `lppx`: Software module to generate the data level ***x***.
* `/Input_File_or_Folder/`: Complete input path to the folder or file to produce the data Level ***x***. In the case of L0, this first parameter is the folder with the raw lidar data files in Licel data file format. For the rest of the data levels, the input is the NetCDF file produced in the previous stage. <u>**Important Note:</u>** It is important to have only licel files in the folder, so check for temporary or logs files inside the folder before running the module.
* `/Output_File`: Complete output path to the output NetCDF filename of the module.
* `analysisParameters.conf`: Configuration file with all the variables needed for the level analysis. For more information on how to configure it, see [section](#configuring-and-running-lpp-modules).


><u>**Important Note:</u>**
>To avoid possible errors and to establish a standardization, use <u>**absolute paths**</u> for all the arguments passed to each module (`/Output_File` and `/Input_File_or_Folder/`).

In the next sections, a step-by-step on how to download/clone, build and run LPP's modules are described.

# Installation

The installation of the LPP software and its dependencies is very straightforward, and shouldn't be a problem. It is performed by running different scripts located in the main directory of the repository. These scripts detect your operative system and install the necessary dependencies (if not present). After the dependencies installation, you will need to compile the modules, task also performed by a script. In this section, you will be guided threought the step-by-step process. If some problem arises, do not hesitate to drop an email to [lidar.processing.pipeline@gmail.com](mailto:[lidar.processing.pipeline@gmail.com]).

Start by downloading the repository from GitHub <https://www.github.com/juanpallotta/LPP>. Uncompress the ZIP file in the most convenient location of your hard disk. After this, you will find:

* `/libLidar`: Folder with C/C++ lidar libraries source code.
* `/LPP_L0`: Folder with C/C++ sources code of the module `lpp0` for producing data level 0.
* `/LPP_L1`: Folder with C/C++ sources code of the module `lpp1` for producing data level 1.
* `/LPP_L2`: Folder with C/C++ sources code of the module `lpp2` for producing data level 2.
* `/LPP_conf_files`: Folder containing different configuration files (`.conf`) for different sites (especially from Latinamerica). Also, the settings file for an automatic run (see later [section](#automatizing-lpp) about the LPP automation).
* `LPP_Python_Plots`: Folder with Python codes for plotting all the data levels products.
* `/signalsTest`: Lidar test files to test this code in Licel datafile format. You will find files from Buenos Aires, Argentina, Sao Paulo and Manaus, Brazil.
* \`install_LPP_Dependencies.sh: Linux shell script to install the basic software/libraries needed to use LPP.
* `/compileAll.sh`: Linux shell script to compile all the modules. Used with the parameter `clean`, all the compiled object files will be removed.
* `/run_LPP_Pipeline.sh`: Linux shell script to run the whole chain automatically. The main settings for an automatic run are configured in the setting file `/LPP_conf_files/LPP_Pipeline_Settings.conf`. More about the automatization of all modules in [Automatizing LPP](#automatizing-lpp) section of this README file.
* `README.md`: This file.

# Setting up the code

The first steps after downloading/cloning the LPP's source code are described in this section. After these steps, LPP will be ready to be used.

<u>**Important Note:</u>** The Linux system must be upgraded before these steps. You can do it issuing this commands in the terminal:

```bash
sudo apt-get update
```
and then
```bash
sudo apt-get upgrade
```

Following, a set of Linux shell scripts are described. To prepare them for the execution, executable permissions must be issued. This can be accomplished by running the following command in the command line while located in the downloaded LPP folder:

```bash
find . -type f -name "*.sh" -exec chmod +x {} \;
```
After this, all the scripts will be able to be executed.

## Installing dependencies

There are a few prerequisites to be installed prior to building LPP. This job can be done by running the Linux shell script:

```bash
./install_LPP_Dependencies.sh 
```

<u>**Important Note:**</u> This is a Linux shell script to install the basic packages (make, g++, and NetCDF libraries). You will be asked for administrator credentials. It is intended to be as general as possible, taking into account different Linux flavours (Ubuntu/Debian, Fedora, Arch). 

For the plotting, LPP uses Python modules. All these Python modules and its dependencies are installed inside `lidar_env`, a local Python virtual environment created in the root directory of this repository. The compiled C/C++ pipeline automatically finds and uses this virtual environment.

## Building the code

To compile all the modules, just run the Linux shell script named `compile_All.sh`. This Linux script that produces the executables of each module inside their folders.

For a clean build, the parameter `clean` must be passed as an argument to the script. This will remove the previous pre-compiled objects.

So, the steps for a clean compilation is:  
1°: Remove the previous compilation data by performing:
```bash
./compileAll.sh clean
```
2°: And then, compile the new binary files issuing the command:
```bash
./compileAll.sh
```
After that, a new set of executables files will be available.
At the moment, the compiler output may show some warnings during the compiling time. All of them will be solved in future versions.

## Configuring and running LPP modules

The behavior of each module is based on the parameters written in its configuration file, passed as the [third argument](#basic-concept-on-how-to-run-lpp-modules). A set of configuration files for different LALINET sites are contained in the `/LPP_conf_files/` folder of this repository. These are text-based files and contain all the variables needed for running all the LPP modules. Its syntax is very straightforward, having to follow only 4 main rules:


1. Comments are defined by "`#`" character. You are free to comment on anything to make the run more understandable for you. The configuration files included in this repository have many comments to explain each variable. <u>**IMPORTANT NOTE: Do not place a comment in the same line of the variable definition after the variable. Comments must be in separate lines of the variables.</u>**
2. Variables definition must follow the convention typo `VAR_NAME = VALUE`. The variable's data type can be integer, float, double, or string, depending on the variable.
3. Some variables have to be set as vectors, ussually, the ones that need one value por channel. Each element must be separated by a comma character "`,`", for instance: `VAR_NAME = VALUE1 , VALUE2 , VALUE3`. The number of elements depends on the variable, and how LPP makes use of it. To minimize the mistakes related to this, please, read the comments in the lines before the variable definition. In case the number of elements doesn't meet the right amount of values, LPP will show a warning and the execution will be stopped.
4. The configuration file <u>**must**</u> be the same for all the LPP modules (`lpp0`, `lpp1`, `lpp2`).

It is worth mentioning that there is no rule for the order of the variables set in the configuration file. The next snippet of code shows an example of how a simple variable is configured (`rInitSig` is the first range of full overlap of the system, for the moment, a single value for all the channels):

```bash
##########################################################################################
# GENERAL PARAMETERS
##########################################################################################

# INITIAL RANGE OF ANALYSIS: rInitSig
rInitSig = 800
```

The following sections describe each module and the variables that must be configured for a correct run. We highly encourage you to run the examples shown and play with its variables to feel comfortable with the uses of the modules.

# Product Data Level 0 Module: Converting raw lidar files in a single NetCDF file

This module is used to merge the raw lidar files located in a folder (passed as first argument), into a single NetCDF file (its absolute path and filename are passed as a second argument). The configuration file is passed as the third argument, as were presented [here](#basic-concept-on-how-to-run-lpp-modules).

An example of how to run this module using the sample signals included in this repository is shown below:

```
./lpp0 /mnt/Disk-1_8TB/Brazil/SPU/20210730/ /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc /home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf
```

Where:

* Executable file `lpp0`: Executable file of the L0 module.
* <u>Example of an absolute input path to the Licel files (`/mnt/Disk-1_8TB/Brazil/SPU/20210730/`)</u>: Absolute input folder path with the raw-lidar files in the Licel data format. Since Licel files have no defined extension, <u>**it is critical that nothing but raw lidar data files must be in this input folder**</u>.
* <u>Example of an absolute output path to save the output NetCDF file (`/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc`)</u>: Absolute output path, <u>**including the file name**</u> of the output NetCDF file, in this example `20210730_L0.nc`. If the output file path contains subfolders, it will be generated automatically (in this example `/LPP_OUT/`).
* <u>Example of an absolute path to the configuration file (`/home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf`)</u>: Absolute path to the configuration file containing the variables needed for the merging.

<!-- - `[Background_Noise_File]`: This fourth argument is optional and is the absolute path to the background noise file. This file is obtained by performing a regular measurement with the telescope fully covered. If this file is provided, the data will be added to the NetCDF file under the variable `Bkg_Noise`. If this file is not provided, a "-" character must be used as the fourth argument.

* `[Overlap_File]`: This fifth argument is optional and is the absolute path to the overlap file. This file must be a text comma-separated file (.cvs), having one overlap file for each channel. The first line must contain the labels of each column, and the first column must contain the range array with the same resolution as the lidar signals. <u>**Important Note:</u> No extra line/s must be contained** at the end of the file.
  In the following lines, an example of the first row and column with its overlap values are shown: -->

For this data level, the parameters needed are described bellow:

```bash
##########################################################################################
# PARAMETERS FOR lpp0
##########################################################################################

# DATE-TIME RANGE TO ANALYZE INSIDE THE FOLDER PASSED AS ARGUMENT TO lpp0
# IF minTime = maxTime --> ALL FILES INSIDE THE FOLDER
minTime = 2022/03/02-01:00:00
maxTime = 2022/03/02-02:00:00

# UTC REFERENCE
Time_Zone = 0.0

# INPUT DATAFILE FORMAT
inputDataFileFormat = LICEL_FILE

# OUTPUT NETCDF DATAFILE FORMAT --> outDataFileFormat
outputDataFileFormat = LALINET_NETCDF

# NOISE FILE OBTAINED WITH THE TELESCOPE COVERED AND THE LASER FIRING.
# ! IF THERE IS NO NOISE FILE: COMMENT THE PATH_DARK_FILE VARIABLE WITH '#'
# ! IF THERE IS    DARK CURRENT SIGNALS: SET THE PATH_DARK_FILE VARIABLE WITH THE FULL PATH
PATH_DARK_FILES = /mnt/Disk-1_8TB/Brazil/SPU/2020/20200721/dark_current/

# OVERLAP FILE.
# ! IF THERE IS NO OVERLAP FILE: COMMENT THE OVERLAP_FILE VARIABLE WITH '#'
# ! IF THERE IS    OVERLAP FILE: SET THE OVERLAP_FILE VARIABLE WITH THE FULL PATH
OVERLAP_FILE = /mnt/Disk-1_8TB/Brazil/SPU/Overlap_Files/overlap_SPU.csv

```

Where:

* `minTime` and `maxTime`: Minimum and maximum time to analyze inside the folder passed as the first argument. The format must be like the example shown above **YYYY/MM/DD-HH:MM:SS**. If `minTime` and `maxTime` are equal, all the files inside the folder passed as first argument will be analyzed.
* `Time_Zone`: Difference hours referenced to UTC. If the time in lidar files is in UTC time, this variable must be set to zero. If the time of the files is set in local time, and for instance, the lidar is from Argentina, it must be set -3.
* `inputDataFileFormat`: At the moment, only Licel (`LICEL_FILE` option) data type files are accepted. There is planned to accept more input data types formats in the future. 
* `outputDataFileFormat`: At the moment, only LALINET (`LALINET_NETCDF`) data type files are accepted. A detailed description of the LALINET data type can be seen in later sections of this document ([LALINET data type format](#lalinet-netcdf-file-format)).
* `PATH_DARK_FILES`: Absolute path to the folder containing the dark-current measurements. This information is not mandatory for LPP to run, so if there are no dark current files, this variable must be commented out using a "#" at the beginning of the line.
* `OVERLAP_FILE`: Absolute path to the overlap file. It must be a comma-separated values (.csv) file, and it must contain one column per channel containing the overlap function. The first row must be the title of each column. If the resolution of the overlap is not the same as the lidar's files, LPP will interpolate the overlap function according to the lidar resolution. This information is not mandatory for LPP to run, so if there is no overlap file, this variable must be commented out using a "#" at the beginning of the line.
Following, an example of an overlap file:

```csv
Range (m),Overlap_355nm,Overlap_532nm,Overlap_1064nm
0.0,0.0,0.0,0.0
10.0,0.1,0.1,0.1
20.0,0.2,0.2,0.2
30.0,0.3,0.3,0.3
40.0,0.4,0.4,0.4
50.0,0.5,0.5,0.5
```
# Product Data Level 1 Module: Lidar signals corrections and layer-mask

This module receives the NetCDF file produced by the previous module (`lpp0`) as its first parameter (in our example, `/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc`). This module will accept the input file while it is in the LALINET NetCDF format; this means, the variable `outputDataFileFormat = LALINET_NETCDF` should be set in the L0's module configuration file.

An example of how to run this module can be:

```
./lpp1 /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.nc /home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf
```

For standarization, it is suggested to use the same configuration file as in module L0 (in this example, `/home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf`).
The sample files included in this repository use one configuration file for all the modules (in the examples shown in this documentation, this file is named `analysisParameters_Brazil.conf`).  
An example of the settings variables for data level 1 contained in a configuration file are:

```bash

##########################################################################################
# PARAMETERS FOR lpp1
##########################################################################################

# DESATURATION
PHO_MAX_COUNT_MHz = 250

# GLUING INFORMATION
# IF NO GLUING SIGNALS IS NEEDED, THE LINES CONTAINING THE VARIABLES indx_Gluing_Low_AN AND indx_Gluing_High_PHO MUST BE COMMENTED
MIN_TOGGLE_RATE_MHZ = 0.5
MAX_TOGGLE_RATE_MHZ = 10
indx_Gluing_Low_AN   = 2 , 6 
indx_Gluing_High_PHO = 3 , 7 

# LASER-BIN-OFFSET
# ARRAY: ONE PER CHANNEL
indxOffset = 2 , 3 , 7 , 5 , 8 , 2 , 9 , 2 , 2 , 2 , 2 , 2 

# INITIAL RANGE OF ANALYSIS: rInitSig
rInitSig = 300

# BACKGROUND CORRECTION METHOD = AUTO/MEAN/PRE_TRIGGER/NO_BKG
BkgCorrMethod = MEAN
range_Bkg_Start = 13000
range_Bkg_Stop  = 14000

# NUMBER OF FILES (EVENTS) THAT WILL BE AVERAGED INTO A SINGLE LIDAR SIGNAL
numEventsToAvg_PDL1 = 10

# WAVELENGHT USED FOR PRODUCT DATA LEVEL 1 (PDL1). INDEXES STARTING FROM 0
# SP
indxWL_PDL1 = 2

# MOLECULAR DATA
# ABSOLUTE PATH TO THE RADIOSOUNDING/MODEL FILE. THIS FILE MUST BE FORMATTED:
# - COMMA SEPARATED
# - RANGE UNIT: METERS
# - TEMPERATURE UNIT: KELVIN
# - PRESSURE UNIT: PASCALS
Path_To_Molecular_File = ./US-StdA_DB_m_K_Pa.csv
# NUMBER OF LINES IN THE HEADER OF THE MOLECULAR FILE TO BE SKIPPED
num_Lines_in_Headers_Molecular_File = 1
# SETTINGS OF THE COLUMN INDEX (0-2) OF THE PARAMETERS: RANGE-TEMPERATURE-PRESSURE IN THE FILE:
Range_column_index_in_File = 0
Temp_column_index_in_File  = 1
Pres_column_index_in_File  = 2

Temperature_at_Lidar_Station_K = 298.15
Pressure_at_Lidar_Station_Pa = 94000.0

```

Below is a description of each of these parameters:

* `PHO_MAX_COUNT_MHz`: Photon-counting maximum counting rate. Used for desaturation photon-counted lidar signals under a non-paralyzable method.
* `MIN_TOGGLE_RATE_MHZ` and `MAX_TOGGLE_RATE_MHZ`: Minumun and maximum rate of photon counting (in MHz) for the gluing procedure. See Licel manual for details ([https://licel.com/manuals/analogpc.pdf](https://licel.com/manuals/analogpc.pdf)). <u>**Important note:**</u> If one of these values are negative, or `MIN_TOGGLE_RATE_MHZ` is greater than `MAX_TOGGLE_RATE_MHZ`, the gluing region is obtained automatically following the SCC algorithms (see [https://doi.org/10.5194/amt-9-491-2016](https://doi.org/10.5194/amt-9-491-2016)).
* `indx_Gluing_Low_AN` and `indx_Gluing_High_PHO`: Indexes of the analog and photon-counting channels for gluing. It can be an array and must have the same number of elements, containing the indexes (starting at 0) of the channels to glue. For instance, in the following example:

```
indx_Gluing_Low_AN   = 2 , 6 
indx_Gluing_High_PHO = 3 , 7 
```

Analog channels 2 and 6 should be glued to photon-counting channels 3 and 7, respectively.

<!-- 
* `indx_Ch_Pol_P`, `indx_Ch_Pol_S` and `Pol_Cal_Constant`: Indexes of the parallel and cross polarized channels for total lidar signal generation. It can be an array and each variable must have the same number of elements, containing the indexes (starting at 0) of the channels. For instance, if analog channel 6 should be added to channel 8 thought the calibration constant `Pol_Cal_Constant`, the setting must be:

```
indx_Ch_Pol_P = 6
indx_Ch_Pol_S = 8
Pol_Cal_Constant = 1.325
```
The total lidar signals is then generated by performing **Tot = Sig_P(indx_Ch_Pol_P) + Pol_Cal_Constant * Sig_S(indx_Ch_Pol_S)**.
-->

* `indxOffset`: The index number of the first bin to consider as range equal to zero. This parameter should be an array with one element for each channel acquired.
* `rInitSig`: First range of full overlap of the system (in meters).
* `BkgCorrMethod`: Background method used for the background subtraction. There are 4 options:
  * `MEAN`: The bias of the lidar signal is obtained by computing the mean average of the bins between `range_Bkg_Start` and `range_Bkg_Stop` (see bellow).
  * `AUTO`: An automated method to compute the bias of the raw lidar signal. This method is recommended in cases where molecular modulation is still detectable at the end of the lidar track recorded. This method is based on guessing a set of biases and a test algorithm to find which of the biases tested is the best.
  * `PRE_TRIGGER`: With this setting, the bias of the lidar signal is taked from the first `indxOffset` bins of the track recorded.
  * `NO_BKG`: No background is subtracted from the lidar signal. Ussually used in ceilometer or simulated data.

* `range_Bkg_Start` and `range_Bkg_Stop`: Start and end of the range used for background correction (in meters, above sea level). If `range_Bkg_Start` or `range_Bkg_Stop` are lower than 0, or `range_Bkg_Start` >= `range_Bkg_Stop`, the background ranges will be obtained automatically. 

* `numEventsToAvg_PDL1`: Variable related to the time averaging for L1 data level products. This parameters tell to `lpp1` the numbers of the lidar profiles to average producing one merged profile. After this, the `time` dimension in the NetCDF file for the L1 data products will be reduced by `numEventsToAvg_PDL1` times. The averaging is applied to the L0 lidar profiles matrix.
* `indxWL_PDL1`: An index (starting from 0) of the channel to use in layer-mask production. It is recommended to use an elastic lidar channel and the highest wavelength in the file for better cloud discrimination.
* `Path_To_Molecular_File`: Path to the plain-text, comma-sepparated (.csv) file containing the radiosonde data. This file must contain the altitude, temperature and pressure of the radiosonde used for the computation of the alpha and beta molecular profiles. The units of these variables are described in the comments of the setting file: altitude in meters (above sea level), temperature in Kelvin and pressure in Pascals. The column order of each parameter (height, temperature and pressure) are described in the variables `Range_column_index_in_File`, `Temp_column_index_in_File` and `Pres_column_index_in_File` (see next lines). This repository has a sample file of US standard model (file `/LPP/LPP_L1/MolData/US-StdA_DB_m_K_Pa_60km.csv`) in case you want to use it (only recommended if no radiosonde is available for the given measurement day). <u>**Important note**</u>: If this variable is a folder path (without pointing to a .csv file), LPP will try to download the closest radiosonde in space and time from the  University of Wyoming (UWY) dataset ([https://weather.uwyo.edu/upperair/sounding.shtml](https://weather.uwyo.edu/upperair/sounding.shtml)).
* `num_Lines_in_Headers_Molecular_File`: Number of header lines in the radiosonde file to be skipped to find the start row of data.
* `Range_column_index_in_File`: Column index of the radiosonde file containing the range values. For this example, index 0 (first column).
* `Temp_column_index_in_File`: Column index of the radiosonde file containing temperature values. For this example, index 1 (second column).
* `Pres_column_index_in_File`: Column index of the radiosonde file containing the pressure values. For this example, index 2 (third column).

The first lines of the `US-StdA_DB_m_K_Pa_60km.csv` file contained in this repository are shown in the next lines (data contained in columns indexes 3 to 7 are not taken into account):

```
0,288.15,1013.27,0,0,1033.81,1.2247
200,286.85,989.48,0,0,1009.26,1.2013
400,285.55,966.13,0,0,985.22,1.1783
600,284.25,943.24,0,0,961.68,1.1557
800,282.95,920.78,0,0,938.62,1.1333
1000,281.65,898.77,0,0,916.05,1.1113
...
```

* `Temperature_at_Lidar_Station_K`: Temperature at ground level in Kelvins (K).
* `Pressure_at_Lidar_Station_Pa`: Pressure at ground level in Pascals (Pa)

# Product Data Level 2 Module: Aerosol optical products

This module receives the NetCDF file produced by the previous module (`lpp1`) as a first parameter (in our example, `/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.nc`). This module will accept the input file while it is in the LALINET NetCDF format; this means, the variable `outputDataFileFormat = LALINET_NETCDF` should be set in the configuration file.

An example of how to run this module can be:

```
./lpp2 /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.n /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1_L2.nc /home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf
```

An example of the variables contained in the configuration file needed for data level 2 can be seen in the next code:

```bash

##########################################################################################
# PARAMETERS FOR lpp2
##########################################################################################

# SELECTION OF THE INVERSION METHOD
# INVERSION_METHOD = FERNALD
INVERSION_METHOD = DIGIROLAMO

# INDEX OF THE CHANNEL TO BE INVERTED (INDEXED FROM 0)
indxWL_PDL2 = 0 , 2 , 6

# NUMBER OF FILES (EVENTS) THAT WILL BE MERGED (AVERAGED) INTO A SINGLE LIDAR SIGNAL
# IF NEGATIVE, ALL THE L0 PRIFILES WILL BE AVERAGED
numEventsToAvg_PDL2 = 60

# ERROR CALCULUS FOR INVERSION. 
# IF MonteCarlo_N_SigSet_Err <=0 THE ERROR ANALYSIS WON'T BE COMPUTED.
MonteCarlo_N_SigSet_Err = 30

# NUMBER OF POINTS USED FOR A SLIDING WINDOWS SMOOTHING. APPLIED TO THE AEROSOL EXTINCTION AND BACKSCATTERING PROFILES. ONE NUMBER PER CHANNEL
avg_Points_Fernald = 5 , 5 , 5

# FERNALD INVERSION PARAMETER
# LR: COULD BE AN ARRAY OR A SINGLE VALUE
LR = 50 , 60 , 70 , 80

# AERONET INFORMATION
# AERONET_FILE: IF ITS DEFINED, THE REST OF AERONET DATA INFORMATION WON'T BE TAKEN INTO ACCOUNT
# AERONET_FILE = /mnt/Disk-1_8TB/Colombia/AERONET_LPP/AERONET_LPP_20220413_20220413_Medellin.lev10.csv

# IF AERONET_FILE IS NOT SET (OR COMMENTED), AERONET_PATH, AERONET_DATA_LEVEL AND AERONET_SITE_NAME MUST BE SET TO BE DOWNLOADED AUTOMATICALLY
AERONET_PATH = /mnt/Disk-1_8TB/Brazil/_AERONET_LPP/

# AERONET_DATA_LEVEL = L10
# AERONET_DATA_LEVEL = L15
AERONET_DATA_LEVEL = L20

# AERONET_SITE_NAME: SEE AT /LPP/LPP_L2/download_aeronet/aeronet_locations_v3_2026.txt FOR THE RIGHT AERONET'S SITE NAME
AERONET_SITE_NAME = Sao_Paulo

# REFERENCE HEIGHT RANGES FOR FERNALD-KLETT INVERSION (ABOVE SEA LEVEL)
heightRef_Inversion_Start_ASL = 7000
heightRef_Inversion_Stop_ASL  = 8000
# LIDAR SIGNAL NORMALIZATION METHOD: MEAN/FIT
reference_method = FIT
# BACKSCATTERING RATIO = R_ref = BetaTot(rRef) / BetaMol(rRef) >1
R_ref = 1

```

A description of each of these parameters is described below:

* `INVERSION_METHOD`: Inversion method used for the data level 2 optical retrievals. There are two options:
  * `FERNALD`: Inversion metod based on the Fernald et. al. inversion method ([https://doi.org/10.1364/AO.23.000652](https://doi.org/10.1364/AO.23.000652)).
  * `DIGIROLAMO`: A modified version of the DiGirolamo et. al. inversion method, described in the paper "Aerosol observations by lidar in the nocturnal boundary layer" ([https://doi.org/10.1364/AO.38.004585](https://doi.org/10.1364/AO.38.004585)). The modified version implemented here does not require knowing the instrumental constant of the atmosphere.  

If the the `INVERSION_METHOD`, is commented or it doesn't exist in the configuration file, the default option is `DIGIROLAMO`.
* `indxWL_PDL2`: Index of the channel used for the inversion (starting at 0). More than one channel can be accepted for the inversion, and the aerosol optical output will have dimensions of `time`, `LR` and `range`. Be sure the channel selected are only elastic, since in the current version of LPP only elastic inversion is possible.
* `numEventsToAvg_PDL2`: Variable related to the time averaging for L2 data level products. This parameters tell to `lpp2` the numbers of lidar profiles to average and produce one merged profile. After this, the `time` dimension in the NetCDF file for the L2 data products will be reduced by `numEventsToAvg_PDL2` times. The averaging is applied to the L0 lidar profiles matrix.
* `MonteCarlo_N_SigSet_Err`: Number of lidar signals set for the Monte Carlo random error analysis (based on the SCC algorithm described in [https://doi.org/10.5194/amt-9-491-2016](https://doi.org/10.5194/amt-9-491-2016)). If `MonteCarlo_N_SigSet_Err` is lower than 0, error analysis won't be computed in the data level 2.
* `avg_Points_Fernald`: Number of points used for the smoothing applied to the inverted retrieved profiles (extinction and backscatter). It has to be the same number of elements that `indxWL_PDL2` parameter.
* `LR`: Lidar ratio used for the inversion. The current version of LPP invert the elastic lidar signals using a constant LR (non-range dependant). Nonetheless, it can be more than one value, each one sepparated by `,`. See the [How the lidar ratios (LR) are managed by LPP](#how-the-lidar-ratios-lr-are-managed-by-lpp) section for more information about how this variable is combined with AERONET data.
* `heightRef_Inversion_Start_ASL` and `heightRef_Inversion_Stop_ASL`: Initial and end reference altitude above sea level (in meters). These ranges are used to calculate the reference height during the inversion procedure. If one of these values is negative, or `heightRef_Inversion_Start_ASL` > `heightRef_Inversion_Stop_ASL`, the reference range is obtained automatically based on the layer-mask.
* `reference_method`: Used to define how the reference value is obtained from the lidar signal, having two values to adopt: `MEAN` and `FIT`. If `MEAN` option is set, a mean value is taken between the altitudes `heightRef_Inversion_Start_ASL` and `heightRef_Inversion_Stop_ASL`. If `FIT` option is set, a Rayleigh-Fit is done within the same ranges and its middle point is taken from the fitted profile.
* `R_ref`: Backscatter ratio at reference altitude, being the ratio for the total to the molecular backscatter. This parameter can control the turbidity of the reference altitude, being `R_ref=1` completely molecular, and higher values mean a more polluted reference altitude.

There are variables related to AERONET, like `AERONET_FILE`, `AERONET_PATH` , `AERONET_DATA_LEVEL` and `AERONET_SITE_NAME`, where if they are properly set, a synergy between lidar data and AERONET is performed. This is explained in the next section.

### AERONET data

AERONET data could be provided manually or LPP can download the information automatically. Here is how:

#### Providing the AERONET data manually

LPP permits to save into the output NetCDF file the AERONET data for the day under analysis. This can be done by just providing the absolute path to the downloaded file in the variable `AERONET_FILE`, ie:

```
AERONET_FILE = /mnt/Disk-1_8TB/Argentina/AERONET_LPP/Pilar_Cordoba_2022-09-08_to_2022-09-08_AOD10_All_points.txt
```

There is no need to enclose the path with inverted commas (`"`).
<u>**IMPORTANT NOTE:</u>**<u> The AERONET data provided must be version 3, downloaded from the link: https://aeronet.gsfc.nasa.gov/new_web/webtool_aod_v3.html.</u>

#### Downloading AERONET data automatically

* `AERONET_PATH`: Absolute path to the AERONET to be used for the synergy.
If `AERONET_PATH` is not set in the settings file (it is commented or not writen), LPP will attempt to download the data. For this, basic data must be provided:
* `AERONET_DATA_LEVEL`: Based on the 3 AERONET data levels: 1.0, 1.5 and 2.0, where should be set as L10, L15 or L20 respectively.
* `AERONET_SITE_NAME`: this is the site name following the AERONET name convention. An updated list of the site names and their coordinates can be found at https://aeronet.gsfc.nasa.gov/aeronet_locations_v3.txt. Bear in mind that the site name provided must be exactly the same as AERONET has it in his web server. If not, data wont be found in their servers and no AERONET data will be downloaded.

To download the AERONET data, LPP uses a Python script to automatize this task. This software can be used independently from LPP and can be found at its Zenodo repository at [https://zenodo.org/records/13242332](https://zenodo.org/records/13242332), DOI: 10.5281/zenodo.13242332 (developed by Nicolas Neves de Oliveira et. al.).

### Lidar-AERONET synergy

If the AERONET data was obtained successfully, the synergy between the AOD obtained from the lidar data is performed. This is performed in three steps:

* **Step 1:** The AERONET's AOD is interpolated at the lidar time, so an AOD value for each lidar profile is created.
* **Step 2:** The AOD is converted at the lidar wavelength under analysis (set in the `indxWL_PDL2` variable) using the right Angstrom exponent from the downloaded AERONET data.
* **Step 3:** Lidar inversion is performed, searching for the best LR to match the lidar's AOD with the AERONET's AOD.

The output NetCDF file will contain all this information in separate groups, as can be seen in the next figure:

 ![L2_Data_AERONET](./Docs/Figures/L2_Data_AERONET.PNG "L2 Data with AERONET variables")

A detailed description of each variable is done in the section [NetCDF file produced for data level 2](#netcdfs-file-produced-for-data-level-2).


### How the lidar ratios (LR) are managed by LPP

The values of the `LR` variable used by `lpp2` during the Fernald inversion depend on whether `LR` is defined in the configuration file and whether AERONET data is available for the synergy analysis. The following table summarizes the four possible scenarios:

|            | with AERONET |         withOUT AERONET         |
|------------|:------------:|:-------------------------------:|
| **with LR**    |  `[20:1:120]`  | Inversion using the LRs provided in the configuration file |
| **withOUT LR** |  `[20:1:120]`  |            `LR = 50 sr`            |

* **When AERONET data is available (`with AERONET`):** Regardless of whether `LR` is defined (`with LR`) or omitted/commented out (`withOUT LR`) in the configuration file, LPP automatically sets `LR` to a sequence ranging from **20 to 120 sr in steps of 1 sr** (`[20:1:120]`). This grid is used to perform the Lidar–AERONET synergy and find the lidar ratio that best matches the AERONET AOD.
* **When AERONET data is not available (`withOUT AERONET`):**
  * **With `LR` defined (`with LR`):** The inversion is performed using the exact lidar ratio value(s) specified in the configuration file.
  * **Without `LR` defined (`withOUT LR`):** If the `LR` variable is commented out or omitted in the configuration file, LPP defaults to a single lidar ratio of **50 sr** (`LR = 50 sr`).

# Automatizing LPP

To run LPP modules automatically, there is a Linux script to do this task. Its name is `run_LPP_Pipeline.sh`, and you can find it in the root folder of this repository. It uses a simple general configuration file located in the configuration folder: `/LPP/LPP_conf_files/LPP_Pipeline_Settings.conf`.

Using `run_LPP_Pipeline.sh`, all the outputs and input paths and file names needed as arguments for every module are automatically generated. In this section, the rules used for automatic folder and filename generation are explained.

An example of this file is shown in the next lines:

```bash
# DATA LEVEL TO PRODUCE IN THE RUN. 
L0="yes"
L1="yes"
L2="yes"

# ABSOLUTE INPUT PATH
PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/20210730/"

# CONFIGURATION FILES
FILE_CONF="/home/LidarAnalysisCode/LPP/LPP_conf_files/analysisParameters_Brazil.conf"
```

As can be seen, a few variables are needed to run LPP automatically. These are:

* `L0`, `L1` and `L2`: Data level to process. By setting `"yes"` or `"no"`, the run of each module can be controlled. These variables are strings, and must be between inverted commas `"` and can be capitalized or not.<u>**Since this file is also a Linux script, do not let spaces before and after the** `=` sign.</u>
* `PATH_IN`: Input path containing the input information for the lowest data level set. This means that, if the lowest data level set is 0 (`L0="yes"`), `PATH_IN` must point to a folder containing the raw lidar files in Licel data file format. The subfolders will also be analyzed and will skipped if contain LPP's processed data.
  The output NetCDF file will be stored in a folder named `/LPP_OUT/` created automatically in the same directory as its raw lidar files.
  If `L0="no"`, and `L1="yes"`, `PATH_IN` variable must be pointing to a <u>**NetCDF file**</u> containing the information generated in module 0, which is the input for the data level 1.

Because there are different ways to store the data files and their folder structures, two examples will be shown in the next section to demonstrate how the folder/files are generated automatically.

* `FILE_CONF`: Absolute path to the configuration file containing the variables of each module.
  To explain how paths are generated automatically, two typical examples are shown. The first one is used in Sao Paulo and Argentinean lidars, where the lidar files produced in a day are stored in a single folder with the full date in its name, as can be seen in the next figure:

 ![SPU_files](./Docs/Figures/SPU_lidar_files.png "SPU lidar files")

It can be seen that inside a single folder, you can find all the files for that day. In this situation, the script `run_LPP_Pipeline.sh` will create the folder `/LPP_OUT/` automatically and the output files of each module will be saved in it. If we take a look inside the folder `/LPP_OUT/`, the NetCDF files created by the modules `lidar_Analysis_PDL0`, `lidar_Analysis_PDL1` and `lidar_Analysis_PDL2` will be found:

 ![SPU_output_folder_files](./Docs/Figures/SPU_files_LPP_folder.png "LPP output folder")

For this example, the results are going to be the same if we set `PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/20210730/"` or `PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/"`, since there is no more folders with data inside `../SPU/` than `/SPU/20210730/`.

In the case of Manaus lidars, the structure of the folder for each measurement can be seen in the next figure:

 ![Manaus_output_folder_files](./Docs/Figures/Manaus_lidar_files.png "LPP output folder")

In this case, the files are stored in a folder with the number of the day, and the data of the month and year are in a higher-order folder. In this scenario, the script `run_LPP_Pipeline.sh` will create the `/LPP_OUT` folder in each subfolder corresponding of the day (i.e., `/17/LPP_OUT`, `/18/LPP_OUT`, etc). Inside of it, the output files of each module are stored:

 ![SPU_output_folder_files](./Docs/Figures/Manaus_files_LPP_folder.png "LPP output folder")
<!--- <p align = "center">
Automatic generated output folder /LPP/ with its files.
</p> --->

So, in case that only one day is needed to be analyzed, the input path should be set as `PATH_IN="/mnt/Disk-1_8TB/Brazil/Manaus/2011/10/17/"`, and if a whole month is needed to be analyzed: `PATH_IN="/mnt/Disk-1_8TB/Brazil/Manaus/2011/10/"`. In this later option, inside each folder corresponding to the days the folder `/LPP/` will be generated.

As can be seen in last Figures, there are also rules for creating the NetCDF files name. `lidar_Analysis_PDL0` will create the L0 data level file using the name of the last subfolder with lidar files, adding `_L0.nc` at the end of its name. The rest of the modules works in the same way adding `_L1` and `_L2` to the input filename of each module, producing the output filename. It can be seen in the last figure the output files of each module, where `lidar_Analysis_PDL0` produces `17_L0.nc`, `lidar_Analysis_PDL1` produces `17_L0_L1.nc`, and `lidar_Analysis_PDL2` produces `17_L0_L1_L2.nc`.

As was mentioned before, `17_L0_L1.nc` contains the information of `17_L0.nc`, and `17_L0_L1_L2.nc`, contains the information of `17_L0_L1.nc`.


# LALINET NetCDF File Format

This section describes in detail the NetCDF's dimensions and variables and saved by each LPP's module.

## NetCDF's File Produced for Data Level 0

This file contains the raw lidar data extracted from the raw lidar files. General information stored in the header files are also saved.

### Dimensions

In this version, 3 dimensions are defined:

```
time
channels
range
```

The length of the `time` dimension is equal to the number of raw lidar signals stored in the variable `Raw_Lidar_Data`. The lenght of this dimmensions is not necessarily the same of the number of files of the input folder (variable name `PATH_IN` in `LPP_Pipeline_Settings.conf` or the first argument passed to `lpp0`). This is because it is possible to set the time range of analysis in the configuration file of this module (variables `minTime`, `maxTime`).


`channels` store the number of channels saved in the file. The length of this dimension is the number of channels contained in the raw lidar files inputs. <u>**Important Note:</u> all the lidar files stored in the input folder must have the same number of channels.** `lpp0` considers that all the files contained in the input folder passed as first argument have the same hardware features. If some changes in the hardware are made during a measurement, please, save them in another folder and analyze them in another run.
`range` dimension stores the range of the lidar tracks recorded (in meters).


### Variables

The variables of the data level 0 are not only the raw lidar signals, but also the data stored in the headers. In next figure, a list of the variables inspected with Panoply software is shown:

 ![NC_File_PDL0](./Docs/Figures/NC_File_PDL0.png "NC File PDL0")

Following, a brief description of the variables (in alphabetical order), is done. The dimensions of each one are shown between parentheses

* `Accumulated_Pulses (channels)`: Number of laser pulses accumulated in for channel.
* `ADC_Bits (channels)`: Number of electronic ADC's bits.
* `Azimuth (time)`: Array with azimuth angle of each saved profile (in degrees).
* `DAQ_Range (channels)`: Maximun DAQ range set in the Licel, in mV.
* `Laser_Source (channels)`: Number of laser source set for each channel.
* `nBins_Ch (channels)`: Number of bins saved for each channel.
* `PMT_Voltage (channels)`: Photomuliplier voltage used in each channel.
* `Polarization (channels)`: Polarization of each channel. Terminology used in the Licel files format: `o: no polarisation`, `s: perpendicular`, `l: parallel`.
* `Raw_Data_Start_Time (time)`: Start time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also refered as UNIX time.
* `Raw_Data_Stop_Time (time)`: Stop time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also refered as UNIX time.
* `Raw_Lidar_Data (time, channels, range)`: Raw lidar data, as it is read from the file, whitout any correction.
* `Wavelengths (channels)`: Array with the wavelenghts recorded in the file (in nanometers).
* `Zenith (time)`: Array with the zenithal angle of each saved profile (in degrees).

### Global attributes

Here, global variables taken from the headers of the raw lidar files. All these data are dimensionless, being single values of any type.

* `Site_Name`: String containing the lidar's site name.
* `Altitude_meter_asl`: Altitude of the lidar site, in meters and above sea level.
* `Latitude_degrees_north`: Double data type with the latitude of the lidar site.
* `Longitude_degrees_east`: Double data type with the longitude of the lidar site.
* `Range_Resolution`: Double data type with the range resolution (in meters).
* `Laser_Frec_1`: Int data type with the laser 1 repetition rate (in Hz).
* `Laser_Frec_2`: Int data type with the laser 2 repetition rate (in Hz).

## NetCDF's File Produced for Data Level 1

All the variables generated in module `lpp1` are stored in a sub-group called `L1_Data`, and the information from data level 0 is mantained in the root structure of the NetCDF file.

### Dimensions

The dimensions name of this sub-group are inherited from L0 data.

```
time
channels
range
```

Due to time averaging, `time` dimension from data L1 could be different to `time` dimension from data L0. `channels` and `range` dimensions are equal to data L0.

### Variables

In the next figure, a glimpse of the `L1_Data` are shown using Panoply software.

 ![NC_File_PDL1](./Docs/Figures/NC_File_PDL1.png "NC File PDL1")

Following, a brief description of the variables (in alphabetical order), is done. The dimensions of each one are shown between parentheses.

* `Azimuth (time)`: Array with azimuth angle of each saved profile (in degrees).
* `Layer_Mask (time, range)`: Matrix with the cloud mask of the measurement. Each point is flagged as cloud free ('0' value) or cloud contaminated ('1' value).
* `Laser_Zero_Bin_Offset (channels)`: Number of points removed from each channel due to the laser offset.
* `MaxRangeAnalysis (time, channels)`: Maximum range of analysis for each averaged profile and each channels. LPP applies an algorithm to detect the last range where the lidar signal is modulated by the atmosphere. These values are used in later algorithms, like layer-mask and automatic bias correction.
* `Pressure_Pa (range)`: Pressure profile (in Pascals) from the radiosonde/model used for the molecular's extinction and backscattering molecular profiles calculation. This array is referenced to the seal level altitude, and it is alredy in the same lidar resolution.
* `Temperature_K (range)`: Temperature profile (in Kelvins) from the radiosonde/model used for the molecular's extinction and backscattering molecular profiles calculation. This array is referenced to the seal level altitude, and it is alredy in the same lidar resolution.
* `Pressure_Ground_Level (time)`: Atmospheric pressure at site level (to be used in future versions of LPP).
  <!-- \* `Range_Corrected_Lidar_Signal_L1 (time, channels, range)`:  Range corrected lidar signals. These signals has all the corrections as the time and spatial averaging set for this data level in the corresponding configuration file passed as third argument. -->
* `Raw_Lidar_Data_L1 (time, channels, range)`: Raw lidar data used in level 1. These signals have the all the corrections need for produce the cloud mask, like zero-bin and bias correction as the time and spatial averaging set for this data level.
* `Start_Time_L1 (time)`: Start time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also referred as UNIX time.
* `Stop_Time_L1 (time)`: Stop time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also referred as UNIX time.
* `Temperature_Ground_Level (time)`: Atmospheric temperature at site level (to be used in future versions of LPP).
* `Zenith (time)`: Array with zenith angle of each saved profile (in degrees).

#### Group `Molecular_Data`
This group contains the molecular profiles (extinction, backscattering and concentration) and the data used for its calculation (temperature and pressure). The profiles are in the same resolution of the lidar signals, and the variables are:
* `Pressure_Pa (range)`: Array with the atmopheric pressure profile ([Pa]) read from the radiosonde data. Already in the same lidar resolution.
* `Temperature_K (range)`: Array with the atmopheric temperature profile ([K]) read from the radiosonde data. Already in the same lidar resolution.
* `N_mol (range)`: Array with the molecular cocentration ([-]), obtained from the temperature and pressure profiles.
* `alpha_mol (range)`: Array with the molecular extinction ([m<sup>-1</sup>]).
* `beta_mol (range)`: Array with the molecular extinction ([m<sup>-1</sup> * sr<sup>-1</sup>]).

## NetCDF's File Produced for Data Level 2

`lpp2` module produces a copy of the NetCDF file made for `lpp1`, adding the results of this data level in the sub-group called `L2_Data`.

### Dimensions

This module adds a new dimension related to the lidar ratios used in the inversion. The dimensions in this sub-group are:

```
time
channels
range
lrs
```

As in `L1_Data` sub-group, `time` dimension is averaged using data from level 0, so it could be different from `time` dimension from the data level 1.
The current version of `lpp2` only accept the inversion of only one wavelength per run. The channel selected for the inversion is set in the variable `indxWL_PDL2` in the configuration file passed as third argument to this module. In this sense, the lidar ratio dimension is added for aerosols optical profiles, where has the dimensions (`time`, `lrs`, `range`).

### Variables

The `L2_Data` sub-group data variables can be observed in the next Figure.

 ![NC_File_PDL2](./Docs/Figures/NC_File_PDL2.png "NC File PDL2")

The variables (in alphabetical order) are described below. The dimensions of each one are shown between parentheses.

* `aerosol_backscatter (time, lrs, range)`: Aerosol backscattering profiles of the channel selected for the inversion. One profile per time and lidar ratio, both set in the configuration file passed as third argument to the `lpp2` module.
* `Aerosol_Extinction (time, lrs, range)`: Aerosol extinction profiles of the channel selected for the inversion. One profile per time and lidar ratio, both set in the configuration file passed as third argument to the `lpp2` module.
* `AOD_LR (time, lrs)`: Aerosols optical depth obtained by integrating the aerosol extinction profile across the `point` dimmension.
* `LRs (lrx)`: Lidar ratios used in the inversion. The values are set in the configuration file as the variable `LR`.
  <!-- \* `Range_Corrected_Lidar_Signal_L2 (time, channels, range)`: Range corrected lidar signals. These signals has all the corrections, as the time and spatial averaging set for this data level in the corresponding confiugation file passed as third argument. -->
* `Start_Time_L2 (time)`: Start time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also refered as UNIX time.
* `Stop_Time_L2 (time)`: Stop time expressed in elapsed seconds since its epoch time (seconds since 1, January 1970). Also refered as UNIX time.
* `Fernald_smooth_bins (channels)`: Number of point to average the elastic lidar signal prior to apply the Fernald inversion. One value per channel.

### Group Attributes

The essential constants needed for applying the Fernald inversion are stored.

* `Averaged_Profiles_L2`: Number of profiles averaged to produce the L2 data.
<!-- * `indxChannel_for_Fernald_inv`: Index number (started from 0) of the channel used to process Fernald inversion. This value is taken from the configuration file and passed as a third argument to `lpp2` in the variable `indxWL_PDL2`.
* `Wavelength_Inverted`: Wavelength inverted in nanometers.
* `Ref_Range`: Range used as a reference in the Fernald inversion. It must be located in the purest molecular range. This is the distance from the lidar line of sight (not altitude).
* `R_ref`: Backscatter ratio at reference altitude (`Ref_Range`) used in the inversion. This value is taken from the configuration file and passed as a third argument to this module in the variable `R_ref`.   -->
  
# Using LPP in Windows 10/11 OS:
In this section, you will find step-by-step instructions for using LPP on Windows 10/11.
## Step 1: Install Windows Subsystem for Linux (WSL)
The easiest way to install it is via the Microsoft Play Store. Open it and search "Ubuntu" in its search bar, you will see something like this:

![Microsoft_Store_Ubuntu_22](./Docs/Figures/Microsoft_Store_Ubuntu.PNG "Microsoft_Store_Ubuntu_22")

Just press the installation button and follow the instructions. Usually, you will have to restart your computer.
This will create an Ubuntu environment inside the Windows OS, and you will be able to use all its capabilities like they were native. Once installed, you can check if there is a virtual partition visible in the Windows file explorer. It will show like in the next figure:

![WSL_en_Explorador](./Docs/Figures/WSL_en_Explorador.PNG "WSL_en_Explorador")

LPP must be copied into this partition in order to run correctly, so once you download from the GitHub web page (https://github.com/juanpallotta/LPP), uncompress it and copy the LPP folder into this virtual partition. For the sake of simplicity, it is highly recommended to copy the LPP folder inside your user folder, located at ``/home/<USER_NAME>``. For instance, in the previous image, LPP can be copied to the folder ``/home/juan/LPP/``.

Running LPP is about modifying the configuration file (a plain text file) and executing it in a terminal. You can use the text editor of your preference for configuring LPP and the WLS for running it. 
Here we’ll explain how to accomplish this but using only one software named Visual Studio Code (VSCode). This is a very powerful tool in which you can do all the tasks in only one place in a highly configurable environment.

## Step 2: Install Visual Studio Code
### On Windows  
1. Visit the Visual Studio Code download page: https://code.visualstudio.com/
2. Download the installer for Windows (64-bit or 32-bit based on your system).
3. Run the downloaded .exe file.
4. Follow the installation wizard:
5. Accept the license agreement.
6. Select the installation location.
7. Choose additional options (e.g., creating a desktop shortcut, adding to PATH).
8. Click Install and wait for the process to complete.
8. Launch VSCode after installation or via the desktop shortcut.

## On Linux
Open your terminal and run the following commands based on your distribution:

### For Debian/Ubuntu-based systems:
``sudo apt update
sudo apt install software-properties-common apt-transport-https wget
wget -q https://packages.microsoft.com/keys/microsoft.asc -O- | sudo apt-key add -
sudo add-apt-repository "deb [arch=amd64] https://packages.microsoft.com/repos/vscode stable main"
sudo apt update
sudo apt install code ``

### For Red Hat/Fedora-based systems:
``sudo rpm --import https://packages.microsoft.com/keys/microsoft.asc
sudo sh -c 'echo -e "[code]\nname=Visual Studio Code\nbaseurl=https://packages.microsoft.com/yumrepos/vscode\nenabled=1\ngpgcheck=1\ngpgkey=https://packages.microsoft.com/keys/microsoft.asc" > /etc/yum.repos.d/vscode.repo'
sudo dnf check-update
sudo dnf install code``

### Manual Installation
1. Download the .deb or .rpm package from Visual Studio Code's website.
2. Install it using your package manager
3. Run in a terminal:
``sudo dpkg -i <file>.deb  # Debian-based systems
sudo rpm -i <file>.rpm   # Red Hat-based systems``

### On macOS
1. Download the latest .dmg file from the Visual Studio Code website.
2. Open the .dmg file and drag the Visual Studio Code icon into the Applications folder.
3. Open VSCode from the Applications folder or via Spotlight search.

## Step 3: Install WSL extension in Visual Studio Code
Go to the extension tab on the right panel in Visual Studio Code (mark 1 in the image below).

![VSCode_install_WSL_extension](./Docs/Figures/VSCode_install_WSL_extension.PNG "VSCode_install_WSL_extension")

Find the search bar and type "WLS" into it. From the results, select the first option. It should match what you see in the previous image. Once selected, find and click the "Install" button (mark 3 of the previous figure). Done.
This extension permits access to the WSL environment installed in Step 1 of this section, where the LPP files must be copied.
The next step is to open the folder of LPP with VSCode. This is done by pressing the “><Connect to…” in the welcome page of VSCode (see next figure).


![VSCode_Connect_to](./Docs/Figures/VSCode_Connect_to.PNG "VSCode_Connect_to")

A pop-up panel will appear in the upper middle area of the screen with various connection options. Click on the “Connect to WSL” option (see next figure).

![VSCode_Connect_to_WSL](./Docs/Figures/VSCode_Connect_to_WSL.png "VSCode_Connect_to_WSL")

After a few seconds, VSCode will be connected to the WSL partition. The lower-left corner will look like what is shown in the next figure:

![VSCode_WSL_connected](./Docs/Figures/VSCode_WSL_Connected.png "VSCode_WSL_connected")

The next and last step is just to press “Open Folder…” from the main page, and the WSL partition with the /LPP/ folder will be able to be opened.

![VSCode_open_WSL_Folder](./Docs/Figures/VSCode_open_WSL_Folder.png "VSCode_open_WSL_Folder")


