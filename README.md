[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.20753322.svg)](https://doi.org/10.5281/zenodo.20753322)

<p align="center">
  <img src="./Docs/Figures/LPP_logo.png" width="200" />
</p>

# Table of content: <!-- omit in toc -->

- [Credits \& contributions](#credits--contributions)
- [Introduction](#introduction)
- [Overall concept of the LPP tool](#overall-concept-of-the-lpp-tool)
  - [Basic concept on how to run LPP modules](#basic-concept-on-how-to-run-lpp-modules)
- [Installation](#installation)
- [Setting up the code](#setting-up-the-code)
  - [Installing LPP](#installing-lpp)
    - [Installing dependencies](#installing-dependencies)
    - [Building the code](#building-the-code)
  - [Configuring and running LPP core modules](#configuring-and-running-lpp-core-modules)
- [Product Data Level 0 Module: Converting raw lidar files in a single NetCDF file](#product-data-level-0-module-converting-raw-lidar-files-in-a-single-netcdf-file)
- [Product Data Level 1 Module: Lidar signals corrections and layer-mask](#product-data-level-1-module-lidar-signals-corrections-and-layer-mask)
- [Product Data Level 2 Module: Aerosol optical products](#product-data-level-2-module-aerosol-optical-products)
    - [AERONET data](#aeronet-data)
      - [Providing the AERONET data manually](#providing-the-aeronet-data-manually)
      - [Downloading AERONET data automatically](#downloading-aeronet-data-automatically)
    - [Lidar-AERONET synergy](#lidar-aeronet-synergy)
    - [How the lidar ratios (LR) are managed by LPP](#how-the-lidar-ratios-lr-are-managed-by-lpp)
- [Automatizing the pipeline](#automatizing-the-pipeline)
- [Plotting LPP products](#plotting-lpp-products)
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
The following people have contributed to the LPP project in various roles:\
<u>**Juan Pallotta:**</u> Software development, methods, and algorithms. LPP tester and bug solver.\
<u>**Kenzo Yoshihara:**</u> LPP developer, tester & bug solver.\
<u>**Silvania Alves De Carvalho:**</u> LPP tester and bug solver. Comparison of LPP results against other platforms.\
<u>**Henrique Barbosa:**</u> Methods, algorithms and research supervisor. Dataset used for the testing.\
<u>**Juan Luis Guerrero Rascado:**</u> Software development for automatic molecular profiles downloader. LPP tester and bug solver.\
<u>**Veronica Cheaz:**</u> Developer and tester for MacBook compatibility and the bulk data analysis script.\
<u>**Nicolas Neves de Oliveira:**</u> Software development for automatic AERONET downloader. LPP tester.\
<u>**Fabio Lopez:**</u> Methods, algorithms. Dataset used for the testing.\
<u>**Diego Arias:**</u> Methods and algorithms.\
<u>**Elena Montilla:**</u> LPP tester & bug solver.\
<u>**Ricardo Forno:**</u> LPP tester & bug solver.\
<u>**Joaquin Medina Puntero:**</u> LPP tester and bug solver.\
<u>**Alexandre Cacheffo:**</u> Reviewers for the research paper.\
<u>**Eduardo Landulfo:**</u> Reviewers for the research paper.\

# Introduction

The LPP is a collection of tools developed in C/C++, Python, and Linux Bash scripts, designed to handle all steps of lidar analysis in a highly automated and configurable way. At its core, **`LPP_core`** provides three compiled C/C++ modules—`lpp0`, `lpp1`, and `lpp2`—each producing a different data level (**L0**, **L1**, and **L2**, respectively). Rather than hardcoding instrument or retrieval choices, `LPP_core` decouples processing logic from configuration: its behavior is controlled entirely through plain-text `.conf` files (`analysisParameters_*.conf`), so complex workflows can be automated with simple Bash or Python scripts without modifying or recompiling the C++ code. In the present version of LPP, only elastic lidar signals are analyzed, though support for depolarization and Raman signals is planned for the near future.\
The first module, **`lpp0`**, converts the raw lidar data files into a single NetCDF file, including detailed information about the instrument and acquisition setup (product data level 0, or **L0** in short). The produced NetCDF file is then processed by **`lpp1`**, which applies the necessary corrections to the raw lidar signals and computes the layer-mask (product data level 1, or **L1** in short). The final step, **`lpp2`**, performs the elastic retrieval of aerosol parameters (product data level 2, or **L2** in short). These modules are located in the `LPP_core` folder of this repository alongside the `LPP_conf_files` folder containing the configuration files.\
The development of LPP is based on the upgraded analysis routines developed by individual LALINET ([www.lalinet.org](https://www.lalinet.org)) groups and hence takes advantage of previous efforts for algorithm comparison within the scope of the LALINET network. The code presented in this repository was tested on Linux Ubuntu 24.04.5 LTS, GCC 13.3.0 and Python 3.12.3.

# Overall concept of the LPP tool

The Lidar Processing Pipeline (LPP) is formed by 3 completely independent modules, which communicate with each other using NetCDF files. Each one of these modules can be executed independently in a Linux command line following the basic rules described in this document. These 3 modules are part of the **LPP core** located in the folder `/LPP_core` of this repository.
These modules are:

* `lpp0`: Transforms all the raw lidar data files used for the run into a single NetCDF file. This output NetCDF file will contain the raw lidar signals and global information about the measurement. The source files are located in the folder `LPP_core/LPP_L0` of this repository. This output is the L0 data level of LPP.
* `lpp1`: Receives the NetCDF file produced by `lpp0` and produces a new NetCDF file defined as data level 1 (L1). The source files are located in the folder `LPP_core/LPP_L1` of this repository. This L1 file contains the same information as data level L0 and adds L1 products. These new data include corrected lidar files (such as laser offset, bias correction, etc.), the layer-mask, temperature and pressure profiles, etc. Also, all the parameters used to produce this output are stored.
* `lpp2`: Receives the NetCDF file produced by `lpp1` and produces a new NetCDF file defined as data level 2 (L2). The source files are located in the folder `LPP_core/LPP_L2` of this repository. This L2 file contains the same data as L0 and L1, adding the optical retrieval from one selected elastic channel. Also, all the parameters used to produce this output are stored.

The output files produced in stages 1 and 2 contain all the information of the previous stage. The new file generated in each module adds the new information of the stage under analysis in a NetCDF's sub-group called **L*x*_Data**, where **x** is the data level number.

The figure below shows an output file inspected with Panoply (<https://www.giss.nasa.gov/tools/panoply/>), illustrating how the data added in the L1 and L2 stages are stored in NetCDF subgroups, while the L0 data reside in the root of the NetCDF file.

![Panoply sub-group](./Docs/Figures/LPP_NetCDF_General_View.png)

The next figure shows the **L*1*_Data** and **L*2*_Data** sub-groups expanded, displaying their variables and attributes:

![Panoply sub-group](./Docs/Figures/LPP_NetCDF_L1_L2.png)

The description of each variable and its dimensions is provided later in this document (section [LALINET Data Type Format](#lalinet-netcdf-file-format)).

One of the key features of LPP is the highly modular, configuration-driven design of **`LPP_core`**, which makes it easy to adapt to any elastic-lidar system following the philosophy _"as simple as possible"_. Because every processing parameter—from time windows, channel gluing, and background correction to radiosonde paths and inversion methods—is read from plain-text `.conf` files (`analysisParameters_*.conf`), **`LPP_core` acts as a stable, unchanging engine whose behavior can be dynamically reconfigured by simple Bash or Python scripts**. Without touching or recompiling a single line of C/C++ code, you can write lightweight wrapper scripts that programmatically update `.conf` variables (e.g., via `sed`, `awk`, or Python) and invoke `lpp0`, `lpp1`, and `lpp2` to automate single-day runs, multi-day archive processing, dynamic dark-current or radiosonde assignment, and parameter sweeps. The repository itself demonstrates this pattern in `LPP_pipeline/run_LPP_Pipeline.sh` (see the [Automatizing the pipeline](#automatizing-the-pipeline) section), which can also serve as a template for your own custom workflows.

## Basic concept on how to run LPP modules

Each LPP module must be executed in a Linux terminal. Once located in the folder corresponding to a module of LPP core (e.g. `/LPP_core/LPP_L0`, `/LPP_core/LPP_L1` or `/LPP_core/LPP_L2`), the following command can be used:

<a name="run_module"></a>

```
$./lppx /Input_File_or_Folder/ /Output_File analysisParameters.conf
```

Where:

* `lppx`: Software module to generate the data level ***x***.
* `/Input_File_or_Folder/`: Complete input path to the folder or file to produce the data Level ***x***. In the case of L0, this first parameter is the folder with the raw lidar data files in Licel data file format. For the rest of the data levels, the input is the NetCDF file produced in the previous stage.\
* `/Output_File`: Complete output path to the output NetCDF filename of the module.
* `analysisParameters.conf`: Configuration file with all the variables needed for the level analysis. For more information on how to configure it, see [Configuring and running LPP core modules](#configuring-and-running-lpp-core-modules).


> <u>**Important Notes:**</u>
>- To avoid possible errors and to establish standardization, use ***absolute paths*** for all arguments passed to each module (`/Output_File` and `/Input_File_or_Folder/`).\
>- It is important to have only Licel files in the folder, so check for temporary or log files inside the folder before running the module.

Although you can run each module independently, it is recommended to run them sequentially using the automation script described in the [Automatizing the pipeline](#automatizing-the-pipeline) section (located in `./LPP_pipeline/`). This script handles all inputs and outputs between the different modules and executes them automatically in the correct order.

The following sections provide a step-by-step guide on how to download/clone, build, and run the LPP modules.

# Installation

Installing LPP and its dependencies is straightforward. The root directory provides an all-in-one installer script, `install_LPP.sh`, which automatically grants executable permissions to all `.sh` scripts, calls `LPP_core/install_LPP_Dependencies.sh` to detect your operating system and install any missing system and Python dependencies, and then calls `LPP_core/compileAll.sh` (`clean` followed by a full build) to compile all `LPP_core` modules. If you prefer, you can also run `LPP_core/install_LPP_Dependencies.sh` and `LPP_core/compileAll.sh` individually as described in the sections below. If you run into any issues, feel free to send an email to [lidar.processing.pipeline@gmail.com](mailto:lidar.processing.pipeline@gmail.com).

Start by downloading or cloning the repository from GitHub <https://www.github.com/juanpallotta/LPP>. If you download the ZIP archive, uncompress it in a convenient location on your disk. Inside the root directory, you will find:

* `/LPP_core`: Core C/C++ source code, configuration files, and build/dependency scripts:
  * `/LPP_core/libLidar`: C/C++ lidar libraries source code.
  * `/LPP_core/LPP_L0`: C/C++ source code of the `lpp0` module for producing data level 0.
  * `/LPP_core/LPP_L1`: C/C++ source code of the `lpp1` module for producing data level 1.
  * `/LPP_core/LPP_L2`: C/C++ source code of the `lpp2` module for producing data level 2.
  * `/LPP_core/LPP_conf_files`: Configuration files (`.conf`) for different sites (especially from Latin America).
  * `/LPP_core/install_LPP_Dependencies.sh`: Shell script to install the required system libraries and Python environments needed by LPP (called automatically by `/install_LPP.sh`).
  * `/LPP_core/compileAll.sh`: Linux shell script to compile all core modules (`lpp0`, `lpp1`, and `lpp2`). Passing `clean` as an argument removes all compiled object files (called automatically by `/install_LPP.sh`).
* `/LPP_pipeline`: Contains the automation script (`run_LPP_Pipeline.sh`) and its settings file (`LPP_Pipeline_Settings.conf`) to run the whole processing chain automatically (see the [Automatizing the pipeline](#automatizing-the-pipeline) section).
* `/LPP_plots`: Python scripts for plotting all data level products (`plot_LPP.py`).
* `/signalsTest`: Lidar test files in Licel format, including datasets from `Argentina`, `Brazil/SPU`, `Holger_Sim`, `LPP_SIM`, and `Pappalardo_2004`.
* `/Docs`: Documentation figures and supporting files.
* `/install_LPP.sh`: Master installation script in the root directory that automatically sets `.sh` permissions and calls `LPP_core/install_LPP_Dependencies.sh` and `LPP_core/compileAll.sh` (`clean` + build) to install and compile LPP in a single step:
  ```bash
  chmod +x install_LPP.sh
  ./install_LPP.sh
  ```
* `README.md`: This file.

Throughout this document, a step-by-step guide on how to use this software package is provided.

# Setting up the code

The first steps after downloading/cloning the LPP source code are described in this section. After these steps, LPP will be ready to use.
Before starting on Debian/Ubuntu systems, it is good practice to update and upgrade the system packages. You can do this by running the following commands in the terminal:

```bash
sudo apt-get update
```
and then
```bash
sudo apt-get upgrade
```

Below, a set of Linux shell scripts is described, which are very useful for installing LPP and its dependencies and for running the automation script.\
To prepare them for execution, executable permissions must be granted. This can be accomplished by running the following command in the terminal from the LPP root folder:

```bash
find . -type f -name "*.sh" -exec chmod +x {} \;
```
After this, all the scripts will be able to be executed.

## Installing LPP

To install LPP's dependencies and compile the core modules, run the following command in the terminal from the LPP root folder:

```bash
./install_LPP.sh
```

This script automates all the steps described in the following sections, including installing dependencies and building the code. If you prefer, you can run the scripts individually as described in the sections below.

### Installing dependencies

There are a few prerequisites to install prior to building LPP. Its dependencies are primarily the C/C++ libraries for the NetCDF data format and Python libraries. All of these can be automatically installed by running the Linux shell script:

```bash
./LPP_core/install_LPP_Dependencies.sh
```

This script is intended to be as general as possible, taking into account different Linux flavours (Ubuntu/Debian, Fedora, Arch) and macOS. On Linux, you will be asked for administrator (`sudo`) credentials to install the system packages. On macOS, [Homebrew](https://brew.sh/) must already be installed and the script must be run as your normal user (do **not** run it with `sudo` or as root).

The Python modules and their dependencies are installed inside their own virtual environment, which is later used by LPP.

### Building the code

After all the dependencies are installed, it is time to compile the `LPP core` modules, located in the `/LPP_core` folder. This is done by running the Linux shell script `compileAll.sh` located inside `/LPP_core`, where the different modules will be compiled independently inside their own folders.
For a clean build, the parameter `clean` must be passed as an argument to the script. This will remove the previous pre-compiled objects.

Thus, the steps for a clean compilation are:  
1. Remove the previous compilation data by running:
```bash
./LPP_core/compileAll.sh clean
```
2. Then, compile the new binary files by running:
```bash
./LPP_core/compileAll.sh
```
After that, a new set of executable files will be available.
In the current version of LPP, no warnings or errors should be issued during this stage. We strongly encourage sharing any warning or error messages via email at [lidar.processing.pipeline@gmail.com](mailto:lidar.processing.pipeline@gmail.com) to help improve the code in future versions.

## Configuring and running LPP core modules

The behavior of each module (`lpp0`, `lpp1`, and `lpp2`) is driven entirely by the parameters written in its configuration file, passed as the [third argument](#basic-concept-on-how-to-run-lpp-modules). A set of site configuration files for different LALINET stations is included in the `/LPP_core/LPP_conf_files/` folder of this repository. These are plain-text (`.conf`) files containing all the variables needed to run all LPP modules. Because they use a simple `KEY = VALUE` format, external **Bash or Python scripts** can easily update specific entries (such as `PATH_DARK_FILES`, `Path_To_Molecular_File`, `minTime`/`maxTime`, or `LR`) before invoking `lpp0`, `lpp1`, and `lpp2`—allowing you to tailor `LPP_core` behavior for batch runs or automated pipelines (as done in `LPP_pipeline/run_LPP_Pipeline.sh`) without modifying the C/C++ source code. Their syntax is very straightforward and follows only 4 main rules:


1. Comments are defined by the "`#`" character. You are free to comment on anything to make the run easier to understand. The configuration files included in this repository contain many comments explaining each variable. <u>**IMPORTANT NOTE: Do not place a comment on the same line as the variable definition. Comments must be on separate lines.**</u>
2. Variable definitions must follow the convention `VAR_NAME = VALUE`. The variable's data type can be integer, float, double, or string, depending on the variable.
3. Some variables must be set as vectors—usually those that require one value per channel. Each element must be separated by a comma ("`,`"), for example: `VAR_NAME = VALUE1 , VALUE2 , VALUE3`. The number of elements depends on the variable and how LPP uses it. To minimize mistakes, please read the comments in the lines preceding each variable definition. If the number of elements does not match the expected count, LPP will display a warning and stop execution.
4. The configuration file should be the same for all LPP modules (`lpp0`, `lpp1`, and `lpp2`).

It is worth mentioning that there is no rule for the order of the variables set in the configuration file. The next code snippet shows an example of how a variable is configured (`rInitSig` is the first range of full overlap of the system—currently a single value for all channels):

```bash
##########################################################################################
# GENERAL PARAMETERS
##########################################################################################

# INITIAL RANGE OF ANALYSIS: rInitSig
rInitSig = 800
```

The following sections describe each module and the variables that must be configured for a successful run. We strongly encourage you to run the examples shown and experiment with their variables to become comfortable using the modules.

# Product Data Level 0 Module: Converting raw lidar files in a single NetCDF file

This module is used to merge the raw lidar files located in a folder (passed as the first argument) into a single NetCDF file (its absolute path and filename are passed as the second argument). The configuration file is passed as the third argument, as presented [here](#basic-concept-on-how-to-run-lpp-modules).
The source files of this module are located in the folder `/LPP_core/LPP_L0/`, so if running it manually you must be located in this folder (alternatively, use `LPP_pipeline/run_LPP_Pipeline.sh` from the repository root as described in [Automatizing the pipeline](#automatizing-the-pipeline)). An example of its usage is shown below:

```
./lpp0 /mnt/Disk-1_8TB/Brazil/SPU/20210730/ /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc /home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf
```

Where:

* Executable file `lpp0`: Executable file of the L0 module.
* <u>Example of an absolute input path to the Licel files (`/mnt/Disk-1_8TB/Brazil/SPU/20210730/`)</u>: Absolute input folder path with the raw lidar files in the Licel data format. Since Licel files have no defined extension, <u>**it is critical that nothing other than raw lidar data files be in this input folder**</u>.
* <u>**Example** of an absolute output path to save the output NetCDF file (`/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc`)</u>: Absolute output path, <u>**including the file name**</u> of the output NetCDF file—in this example `20210730_L0.nc`. If the output file path contains subfolders, they will be generated automatically (in this example `/LPP_OUT/`).
* <u>Example of an absolute path to the configuration file (`/home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf`)</u>: Absolute path to the configuration file containing the variables needed for merging.

For this data level, the parameters needed in the configuration file (in this example, `analysisParameters_SPU.conf`) are described below:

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

* `minTime` and `maxTime`: Minimum and maximum time to analyze inside the folder passed as the first argument. The format must match the example shown above: **YYYY/MM/DD-HH:MM:SS**. If `minTime` and `maxTime` are equal, all files inside the folder passed as the first argument will be analyzed.
* `Time_Zone`: Time difference in hours relative to UTC. If timestamps in the lidar files are in UTC, this variable must be set to zero. If the files use local time—for instance, for a lidar in Argentina—it must be set to -3.
* `inputDataFileFormat`: At the moment, only Licel (`LICEL_FILE` option) files are supported. Support for additional input data formats is planned for the future.
* `outputDataFileFormat`: At the moment, only LALINET (`LALINET_NETCDF`) files are supported. A detailed description of the LALINET data format can be found in later sections of this document ([LALINET data type format](#lalinet-netcdf-file-format)).
* `PATH_DARK_FILES`: Absolute path to the folder containing the dark-current measurements. This information is not mandatory for LPP to run, so if there are no dark-current files, this variable must be commented out using a "#" at the beginning of the line.
* `OVERLAP_FILE`: Absolute path to the overlap file. It must be a comma-separated values (.csv) file containing one column per channel with the overlap function. The first row must be the header title of each column. If the resolution of the overlap file differs from that of the lidar files, LPP will interpolate the overlap function to match the lidar resolution. This information is not mandatory for LPP to run, so if there is no overlap file, this variable must be commented out using a "#" at the beginning of the line.
Below is an example of an overlap file:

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

This module receives the NetCDF file produced by the previous module (`lpp0`) as its first parameter (in our example, `/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc`). This module accepts the input file as long as it is in the LALINET NetCDF format, meaning the variable `outputDataFileFormat = LALINET_NETCDF` should be set in the L0 module configuration file.

An example of how to run this module is:

```
./lpp1 /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0.nc /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.nc /home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf
```

For standardization, it is recommended to use the same configuration file as in module L0 (in this example, `/home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf`).
The sample files included in this repository use one configuration file for all modules (in the examples shown in this documentation, this file is named `analysisParameters_SPU.conf`).  
An example of the data level 1 settings in a configuration file is shown below:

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
Path_To_Molecular_File = /home/LPP/LPP_core/LPP_L1/MolData/US-StdA_DB_m_K_Pa_60km.csv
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

* `PHO_MAX_COUNT_MHz`: Photon-counting maximum counting rate. Used for desaturating photon-counted lidar signals under a non-paralyzable method.
* `MIN_TOGGLE_RATE_MHZ` and `MAX_TOGGLE_RATE_MHZ`: Minimum and maximum photon-counting rates (in MHz) for the gluing procedure. See the Licel manual for details ([https://licel.com/manuals/analogpc.pdf](https://licel.com/manuals/analogpc.pdf)). <u>**Important note:**</u> If either of these values is negative, or `MIN_TOGGLE_RATE_MHZ` is greater than `MAX_TOGGLE_RATE_MHZ`, the gluing region is determined automatically following the SCC algorithms (see [https://doi.org/10.5194/amt-9-491-2016](https://doi.org/10.5194/amt-9-491-2016)).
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

* `indxOffset`: Index number of the first bin to consider as range equal to zero. This parameter should be an array with one element per acquired channel.
* `rInitSig`: First range of full overlap of the system (in meters). Same for all channels of the system.
* `BkgCorrMethod`: Method used for background subtraction. There are 4 options:
  * `MEAN`: The bias of the lidar signal is obtained by computing the mean of the bins between `range_Bkg_Start` and `range_Bkg_Stop` (see below).
  * `AUTO`: An automated method to compute the bias of the raw lidar signal. This method is recommended when molecular modulation is still detectable at the end of the recorded lidar track. It works by testing a set of candidate biases and selecting the best one.
  * `PRE_TRIGGER`: With this setting, the bias of the lidar signal is taken from the first `indxOffset` bins of the recorded track.
  * `NO_BKG`: No background is subtracted from the lidar signal. Usually used for ceilometer or simulated data.

* `range_Bkg_Start` and `range_Bkg_Stop`: Start and end of the range used for background correction (in meters above sea level). <u>**Important note:**</u> If either `range_Bkg_Start` or `range_Bkg_Stop` is lower than 0, or `range_Bkg_Start` >= `range_Bkg_Stop`, the background ranges will be obtained automatically. 

* `numEventsToAvg_PDL1`: Variable controlling time averaging for L1 data level products. This parameter tells `lpp1` how many lidar profiles to average to produce one merged profile. Consequently, the `time` dimension in the NetCDF file for L1 data products will be reduced by a factor of `numEventsToAvg_PDL1`. The averaging is applied to the L0 lidar profiles matrix.
* `indxWL_PDL1`: Index (starting from 0) of the channel to use in layer-mask production. It is recommended to use an elastic lidar channel and the highest wavelength in the file for better cloud discrimination.
* `Path_To_Molecular_File`: Path to the plain-text, comma-separated (.csv) file containing the radiosonde data. This file must contain the altitude, temperature, and pressure of the radiosonde used to compute the molecular extinction and backscattering profiles. The units of these variables are described in the comments of the configuration file: altitude in meters (above sea level), temperature in Kelvin, and pressure in Pascals. The column order of each parameter (height, temperature, and pressure) is specified in the variables `Range_column_index_in_File`, `Temp_column_index_in_File`, and `Pres_column_index_in_File` (see below). This repository includes a sample US standard atmosphere file (`/LPP_core/LPP_L1/MolData/US-StdA_DB_m_K_Pa_60km.csv`) in case no radiosonde is available for the given measurement day. <u>**Important note:**</u> If this variable is a folder path (without pointing to a .csv file), LPP will try to download the closest radiosonde in space and time from the University of Wyoming (UWY) dataset ([https://weather.uwyo.edu/upperair/sounding.shtml](https://weather.uwyo.edu/upperair/sounding.shtml)) using the bundled downloader described below.
For automatic or standalone radiosonde downloads, LPP bundles the **`GetRadiosounding`** utility in `/LPP_core/LPP_L1/GetRadiosounding/`. Its dedicated Python virtual environment (`LPP_core/LPP_L1/GetRadiosounding/venv`) and dependencies are set up automatically when you run `./install_LPP_Dependencies.sh` (which calls `install_rad_wyoming.sh`). The core Python script `get_UWyoming_snd.py`—invoked automatically by `lpp1` via that `venv` whenever `Path_To_Molecular_File` points to a folder—downloads University of Wyoming atmospheric soundings by WMO station ID, station file, or lidar coordinates and exports LPP-ready `.csv` files. For standalone CLI usage, `run_rad_wyoming.sh` wraps `get_UWyoming_snd.py` to activate and deactivate `venv` automatically (see `/LPP_core/LPP_L1/GetRadiosounding/README.md` for options and examples), while `run_radiosonde_by_date.sh` provides a configurable Bash template for batch-downloading soundings across `YYYYMMDD` measurement folders.
* `num_Lines_in_Headers_Molecular_File`: Number of header lines in the radiosonde file to skip to find the start row of data.
* `Range_column_index_in_File`: Column index of the radiosonde file containing the range values. For this example, index 0 (first column).
* `Temp_column_index_in_File`: Column index of the radiosonde file containing the temperature values. For this example, index 1 (second column).
* `Pres_column_index_in_File`: Column index of the radiosonde file containing the pressure values. For this example, index 2 (third column).

The first few lines of the `US-StdA_DB_m_K_Pa_60km.csv` file included in this repository are shown below (data in column indexes 3 to 7 are ignored):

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
* `Pressure_at_Lidar_Station_Pa`: Pressure at ground level in Pascals (Pa).

# Product Data Level 2 Module: Aerosol optical products

This module receives the NetCDF file produced by the previous module (`lpp1`) as its first parameter (in our example, `/mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.nc`). This module accepts the input file as long as it is in the LALINET NetCDF format, meaning the variable `outputDataFileFormat = LALINET_NETCDF` should be set in the configuration file.

An example of how to run this module is:

```
./lpp2 /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1.nc /mnt/Disk-1_8TB/Brazil/SPU/20210730/LPP_OUT/20210730_L0_L1_L2.nc /home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf
```

An example of the data level 2 variables in a configuration file is shown below:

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

# AERONET_SITE_NAME: SEE AT /LPP/LPP_core/LPP_L2/download_aeronet/aeronet_locations_v3_2026.txt FOR THE RIGHT AERONET'S SITE NAME
AERONET_SITE_NAME = Sao_Paulo

# REFERENCE HEIGHT RANGES FOR FERNALD-KLETT INVERSION (ABOVE SEA LEVEL)
heightRef_Inversion_Start_ASL = 7000
heightRef_Inversion_Stop_ASL  = 8000
# LIDAR SIGNAL NORMALIZATION METHOD: MEAN/FIT
reference_method = FIT
# BACKSCATTERING RATIO = R_ref = BetaTot(rRef) / BetaMol(rRef) >1
R_ref = 1

```

Each of these parameters is described below:

* `INVERSION_METHOD`: Inversion method used for the data level 2 optical retrievals. There are two options:
  * `FERNALD`: Inversion method based on the Fernald et al. inversion method ([https://doi.org/10.1364/AO.23.000652](https://doi.org/10.1364/AO.23.000652)).
  * `DIGIROLAMO`: A modified version of the Di Girolamo et al. inversion method, described in the paper "Aerosol observations by lidar in the nocturnal boundary layer" ([https://doi.org/10.1364/AO.38.004585](https://doi.org/10.1364/AO.38.004585)). The modified version implemented here does not require knowing the instrumental constant of the atmosphere since it works with normalized lidar signals. In this sense, a good reference range must be defined (manually or automatically). 

If `INVERSION_METHOD` is commented out or omitted from the configuration file, the default option is `DIGIROLAMO`.
* `indxWL_PDL2`: Index of the channel used for the inversion (starting at 0). More than one channel can be specified for the inversion, and the aerosol optical output will have dimensions of `time`, `LR`, and `range`. Make sure only elastic channels are selected, since the current version of LPP only supports elastic inversion.
* `numEventsToAvg_PDL2`: Variable controlling time averaging for L2 data level products. This parameter tells `lpp2` how many lidar profiles to average to produce one merged profile. Consequently, the `time` dimension in the NetCDF file for L2 data products will be reduced by a factor of `numEventsToAvg_PDL2`. The averaging is applied to the L0 lidar profiles matrix.
* `MonteCarlo_N_SigSet_Err`: Number of lidar signal sets for the Monte Carlo random error analysis (based on the SCC algorithm described in [https://doi.org/10.5194/amt-9-491-2016](https://doi.org/10.5194/amt-9-491-2016)). If `MonteCarlo_N_SigSet_Err` is lower than 0, error analysis will not be computed.
* `avg_Points_Fernald`: Number of points used for smoothing the retrieved profiles (extinction and backscatter). It must have the same number of elements as the `indxWL_PDL2` parameter.
* `LR`: Lidar ratio used for the inversion. The current version of LPP inverts elastic lidar signals using a constant LR (non-range-dependent). However, multiple values can be provided, each separated by `,`. See the [How the lidar ratios (LR) are managed by LPP](#how-the-lidar-ratios-lr-are-managed-by-lpp) section for more information about how this variable is combined with AERONET data.
* `heightRef_Inversion_Start_ASL` and `heightRef_Inversion_Stop_ASL`: Initial and final reference altitudes above sea level (in meters). These ranges are used to calculate the reference height during the inversion procedure. If either value is negative, or `heightRef_Inversion_Start_ASL` > `heightRef_Inversion_Stop_ASL`, the reference range is obtained automatically based on the layer-mask.
* `reference_method`: Defines how the reference value is obtained from the lidar signal, accepting two values: `MEAN` and `FIT`. If `MEAN` is set, a mean value is taken between the altitudes `heightRef_Inversion_Start_ASL` and `heightRef_Inversion_Stop_ASL`. If `FIT` is set, a Rayleigh fit is performed within the same range and its midpoint is taken from the fitted profile.
* `R_ref`: Backscatter ratio at the reference altitude, defined as the ratio of total to molecular backscatter. This parameter controls the assumed turbidity of the reference altitude, where `R_ref=1` is purely molecular and higher values represent a more polluted reference altitude.

The AERONET-related variables (`AERONET_FILE`, `AERONET_PATH`, `AERONET_DATA_LEVEL`, and `AERONET_SITE_NAME`), when properly set, enable a synergy analysis between lidar data and AERONET. This is explained in the next section.

### AERONET data

AERONET data can be provided manually, or LPP can download the information automatically. Here is how:

#### Providing the AERONET data manually

LPP can save the AERONET data for the analyzed day into the output NetCDF file. This is done by providing the absolute path to the downloaded file in the variable `AERONET_FILE`, e.g.:

```
AERONET_FILE = /mnt/Disk-1_8TB/Argentina/AERONET_LPP/Pilar_Cordoba_2022-09-08_to_2022-09-08_AOD10_All_points.txt
```

There is no need to enclose the path in quotation marks (`"`).
<u>**IMPORTANT NOTE:**</u> <u>The AERONET data provided must be version 3, downloaded from: https://aeronet.gsfc.nasa.gov/new_web/webtool_aod_v3.html.</u>

#### Downloading AERONET data automatically

* `AERONET_PATH`: Absolute path to the local folder where automatically downloaded AERONET data will be saved and read for the synergy.
If `AERONET_FILE` is not set (commented out or omitted), **`AERONET_PATH`**, **`AERONET_DATA_LEVEL`**, and **`AERONET_SITE_NAME`** must all be set in the configuration file for LPP to download the data automatically:
* `AERONET_DATA_LEVEL`: Corresponds to the 3 AERONET data levels (1.0, 1.5, and 2.0), which should be set as `L10`, `L15`, or `L20`, respectively.
* `AERONET_SITE_NAME`: The site name following the AERONET naming convention. An updated list of site names and their coordinates can be found at https://aeronet.gsfc.nasa.gov/aeronet_locations_v3.txt. Keep in mind that the site name provided must match the exact name on the AERONET web server; otherwise, no AERONET data will be found or downloaded.

To download the AERONET data, LPP uses a Python script to automate this task. This software can be used independently from LPP and can be found at its Zenodo repository at [https://zenodo.org/records/13242332](https://zenodo.org/records/13242332), DOI: 10.5281/zenodo.13242332 (developed by Nicolas Neves de Oliveira et al.).

### Lidar-AERONET synergy

When AERONET data is obtained successfully, the synergy with the AOD derived from the lidar data is performed in three steps:

* **Step 1:** The AERONET AOD is interpolated to the lidar time, creating an AOD value for each lidar profile.
* **Step 2:** The AOD is converted to the lidar wavelength under analysis (set in the `indxWL_PDL2` variable) using the corresponding Ångström exponent from the downloaded AERONET data.
* **Step 3:** Lidar inversion is performed, searching for the best LR to match the lidar AOD with the AERONET AOD.

The output NetCDF file will contain all this information in separate groups, as shown in the next figure:

 ![L2_Data_AERONET](./Docs/Figures/L2_Data_AERONET.PNG "L2 Data with AERONET variables")

A detailed description of each variable is provided in the section [NetCDF's File Produced for Data Level 2](#netcdfs-file-produced-for-data-level-2).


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

# Automatizing the pipeline

To run LPP modules automatically, a Linux script is provided: `LPP_pipeline/run_LPP_Pipeline.sh`, along with its settings file `LPP_pipeline/LPP_Pipeline_Settings.conf`. You can run it from the repository root using the default settings file or pass a custom settings file as an argument:

```bash
./LPP_pipeline/run_LPP_Pipeline.sh
# or with a custom settings file:
./LPP_pipeline/run_LPP_Pipeline.sh /path/to/custom_settings.conf
```

Using `run_LPP_Pipeline.sh`, all module paths, input/output filenames, `PATH_DARK_FILES` updates, and post-processing plots are handled automatically. An example of `LPP_Pipeline_Settings.conf` is shown below:

```bash
# DATA LEVEL TO PRODUCE IN THE RUN. 
L0="yes"
L1="yes"
L2="yes"

# ABSOLUTE INPUT PATH
PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/20210730/"

# CONFIGURATION FILES
FILE_CONF="/home/LPP/LPP_core/LPP_conf_files/analysisParameters_SPU.conf"
```

The settings variables are:

* `L0`, `L1`, and `L2`: Data levels to process. Setting `"yes"` or `"no"` controls whether each module runs. These variables are strings, must be enclosed in quotation marks (`"`), and are case-insensitive (parsed as `KEY="VALUE"` pairs by `run_LPP_Pipeline.sh`). When `L0="yes"` and `L2="yes"`, `L1` is enabled automatically since L2 depends on L1 outputs.
* `PATH_IN`: Input path containing the data for the lowest enabled data level. `run_LPP_Pipeline.sh` automatically detects whether `PATH_IN` is a file or directory and operates in one of three modes:
  * **Single NetCDF file (`L0="no"`):** When `PATH_IN` points to an existing NetCDF file, `L0` must be `"no"` and at least `L1="yes"` or `L2="yes"` must be enabled (`PATH_DARK_FILES` in `FILE_CONF` is left untouched). For example, if `L0="no"` and `L1="yes"`, `PATH_IN` points to an `_L0.nc` file produced by `lpp0`.
  * **Single-dataset directory (`L0="yes"`):** When `PATH_IN` points directly to a leaf folder of raw Licel files (or a single `<measurement>/data/` folder), `run_LPP_Pipeline.sh` processes that dataset and creates `/LPP_OUT/` inside it. If `PATH_IN` is a direct leaf folder, `PATH_DARK_FILES` in `FILE_CONF` is kept as configured.
  * **Bulk recursive directory discovery (`L0="yes"`):** When `PATH_IN` points to a parent archive containing multiple subfolders, `run_LPP_Pipeline.sh` recursively discovers all target datasets (skipping `LPP_OUT` and `dark_current` folders) and processes them sequentially in `BULK MODE`.
    * If a discovered measurement folder contains a `data/` subdirectory (with Licel files directly inside `data/` or in subdirectories under `data/`), `run_LPP_Pipeline.sh` queues the data folder(s) and **automatically updates `PATH_DARK_FILES` in `FILE_CONF`**: setting it to the sibling `dark_current/` folder if present, or commenting out `PATH_DARK_FILES` if no `dark_current/` folder exists.
    * For nested leaf folders without a `data/` structure, `PATH_DARK_FILES` is commented out automatically before processing.
* `FILE_CONF`: Absolute path to the `LPP_core` configuration file containing the parameters for `lpp0`, `lpp1`, and `lpp2`.

Because there are different ways to organize data files and folder structures, two examples are shown below to demonstrate how output folders and filenames are generated automatically.

The first is used for São Paulo and Argentinean lidars, where the lidar files produced in a day are stored in a single folder named with the full date, as shown in the next figure:

 ![SPU_files](./Docs/Figures/SPU_lidar_files.png "SPU lidar files")

It can be seen that inside a single folder, you find all the files for that day. In this situation, the script `run_LPP_Pipeline.sh` will create the folder `/LPP_OUT/` automatically, and the output files of each module will be saved inside it. Looking inside `/LPP_OUT/`, you will find the NetCDF files created by `lpp0`, `lpp1`, and `lpp2`:

 ![SPU_output_folder_files](./Docs/Figures/SPU_files_LPP_folder.png "LPP output folder")

For this example, the results will be the same whether we set `PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/20210730/"` or `PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/"`, since there are no other folders containing data inside `../SPU/` besides `/SPU/20210730/`.

In the case of Manaus lidars, the folder structure for each measurement is shown in the next figure:

 ![Manaus_output_folder_files](./Docs/Figures/Manaus_lidar_files.png "LPP output folder")

In this case, the files are stored in a folder named after the day of the month, while the month and year are in parent folders. In this scenario, `run_LPP_Pipeline.sh` discovers each day folder and creates the `/LPP_OUT` folder inside it (i.e., `/17/LPP_OUT`, `/18/LPP_OUT`, etc.). Inside it, the output files of each module are stored:

 ![SPU_output_folder_files](./Docs/Figures/Manaus_files_LPP_folder.png "LPP output folder")
<!--- <p align = "center">
Automatic generated output folder /LPP/ with its files.
</p> --->

Thus, if only one day needs to be analyzed, the input path should be set as `PATH_IN="/mnt/Disk-1_8TB/Brazil/Manaus/2011/10/17/"`, whereas if a whole month needs to be analyzed, use `PATH_IN="/mnt/Disk-1_8TB/Brazil/Manaus/2011/10/"`. In the latter case, the `/LPP_OUT/` folder will be generated inside each day's folder.

As shown in the previous figures, there are also rules for naming the output NetCDF files. `lpp0` creates the L0 data level file using the name of the last subfolder containing lidar files (or the `YYYYMMDD` date folder name when the path ends in `/YYYYMMDD/data/`) and appending `_L0.nc`. The remaining modules work in the same way, appending `_L1` and `_L2` to the input filename of each module to produce the output filename (e.g., `17_L0.nc`, `17_L0_L1.nc`, and `17_L0_L1_L2.nc`). Because each higher level embeds the previous levels' groups, when `run_LPP_Pipeline.sh` chains `L0` → `L1` → `L2`, it removes the intermediate `_L0.nc` file after `lpp1` succeeds and the intermediate `_L1.nc` file after `lpp2` succeeds.

Once the highest enabled processing level finishes, `run_LPP_Pipeline.sh` **automatically runs `LPP_plots/plot_LPP.py`** (using `LPP_core/lidar_env/bin/python3` when available, falling back to `./lidar_env/bin/python3` or system `python3`) on the resulting NetCDF file, saving the generated plots into `LPP_OUT/` (or the input NetCDF file's directory in single-file mode).

# Plotting LPP products

LPP includes the Python visualization script `LPP_plots/plot_LPP.py` to generate publication-quality (300 DPI) PNG plots from processed L1 and L2 NetCDF files. It is **invoked automatically** at the end of `LPP_pipeline/run_LPP_Pipeline.sh`, and can also be **run standalone** from the command line using the Python virtual environment created by `./install_LPP_Dependencies.sh`:

```bash
# From the LPP root directory:
./LPP_core/lidar_env/bin/python3 LPP_plots/plot_LPP.py <nc_file> <output_dir>

# Or from inside LPP_plots/:
../LPP_core/lidar_env/bin/python3 plot_LPP.py <nc_file> <output_dir>
```

Where `<nc_file>` is the path to an L1 or L2 NetCDF file and `<output_dir>` is the target directory for the output PNGs (created automatically if it does not exist). Depending on which groups and variables are present in the NetCDF file (`L1_Data` and `L2_Data`), `plot_LPP.py` automatically skips unavailable products and generates plots for:

* **L1 products:** Layer mask (`Layer_Mask`) and L1 raw lidar signals.
* **L2 products:** Range-corrected lidar signals (2D profiles and colormaps), Ångström exponent, aerosol layer center of mass, aerosol backscatter profiles (per `LR` or Lidar–AERONET synergy, plus mean ± 1 std profiles), and AERONET vs. lidar AOD comparisons when synergy data is available.

# LALINET NetCDF File Format

This section describes in detail the NetCDF dimensions and variables saved by each LPP module.

## NetCDF's File Produced for Data Level 0

This file contains the raw lidar data extracted from the raw lidar files. General information stored in the file headers is also saved.

### Dimensions

In this version, 3 dimensions are defined:

```
time
channels
range
```

The length of the `time` dimension equals the number of raw lidar signals stored in the variable `Raw_Lidar_Data`. The length of this dimension is not necessarily equal to the number of files in the input folder (variable `PATH_IN` in `LPP_Pipeline_Settings.conf`, or the first argument passed to `lpp0`), because you can set the analysis time range in the configuration file of this module (variables `minTime`, `maxTime`).


`channels` stores the number of channels saved in the file. The length of this dimension is the number of channels contained in the raw lidar input files. <u>**Important Note:** all lidar files stored in the input folder must have the same number of channels.</u> `lpp0` assumes that all files in the input folder passed as the first argument have the same hardware features. If hardware changes are made during a measurement, please save those files in a separate folder and analyze them in a separate run.
The `range` dimension stores the range of the recorded lidar tracks (in meters).


### Variables

The variables of data level 0 include not only the raw lidar signals, but also the metadata stored in the headers. The next figure shows the list of variables inspected with Panoply:

 ![NC_File_PDL0](./Docs/Figures/NC_File_PDL0.png "NC File PDL0")

A brief description of each variable (in alphabetical order) is given below, with its dimensions shown in parentheses:

* `Accumulated_Pulses (channels)`: Number of laser pulses accumulated per channel.
* `ADC_Bits (channels)`: Number of electronic ADC bits.
* `Azimuth (time)`: Array with the azimuth angle of each saved profile (in degrees).
* `Bkg_Noise (channels, range)`: Dark-current background profiles (present only when `PATH_DARK_FILES` is configured).
* `DAQ_Range (channels)`: Maximum DAQ range set in the Licel, in mV.
* `DAQ_type (channels)`: Acquisition type per channel (`0`: Analog, `1`: Digital/Photon-counting).
* `File_Names (time)`: Input filenames corresponding to each stored profile.
* `Laser_Source (channels)`: Laser source number set for each channel.
* `nBins_Ch (channels)`: Number of bins saved for each channel.
* `Overlap (channels, range)`: Overlap profiles (present only when `OVERLAP_FILE` is configured).
* `PMT_Voltage (channels)`: Photomultiplier voltage used in each channel.
* `Polarization (channels)`: Polarization of each channel. Terminology used in the Licel file format: `o: no polarisation`, `s: perpendicular`, `l: parallel`.
* `range (range)`: Range values of the recorded lidar tracks (in meters).
* `Raw_Data_Start_Time (time)`: Start time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Raw_Data_Stop_Time (time)`: Stop time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Raw_Lidar_Data (time, channels, range)`: Raw lidar data, as read from the file, without any correction.
* `Wavelengths (channels)`: Array with the wavelengths recorded in the file (in nanometers).
* `Zenith (time)`: Array with the zenith angle of each saved profile (in degrees).

### Global attributes

These are global attributes taken from the headers of the raw lidar files. All of them are dimensionless scalar values of various types:

* `Site_Name`: String containing the lidar site name.
* `Altitude_meter_asl`: Altitude of the lidar site, in meters above sea level.
* `Latitude_degrees_north`: Double data type with the latitude of the lidar site.
* `Longitude_degrees_east`: Double data type with the longitude of the lidar site.
* `Range_Resolution`: Double data type with the range resolution (in meters).
* `Laser_Frec_1`: Double data type with the laser 1 repetition rate (in Hz).
* `Laser_Frec_2`: Double data type with the laser 2 repetition rate (in Hz).

## NetCDF's File Produced for Data Level 1

All variables generated in module `lpp1` are stored in a sub-group called `L1_Data`, while the information from data level 0 is maintained in the root structure of the NetCDF file.

### Dimensions

The dimension names of this sub-group are:

```
time_avg_L1
channels
range
```

Due to time averaging, the `time_avg_L1` dimension in L1 data may differ from the `time` dimension in L0 data. The `channels` and `range` dimensions are equal to those in L0 data.

### Variables

In the next figure, an overview of `L1_Data` is shown using Panoply.

 ![NC_File_PDL1](./Docs/Figures/NC_File_PDL1.png "NC File PDL1")

A brief description of each variable (in alphabetical order) is given below, with its dimensions shown in parentheses:

* `Azimuth_AVG_L1 (time_avg_L1)`: Array with the azimuth angle of each averaged profile (in degrees).
* `Laser_Zero_Bin_Offset (channels)`: Number of points removed from each channel due to the laser offset.
* `Layer_Mask (time_avg_L1, range)`: Matrix with the cloud mask of the measurement. Each point is flagged as cloud-free ('0' value) or cloud-contaminated ('1' value).
* `MaxRangeAnalysis (time_avg_L1, channels)`: Maximum range of analysis for each averaged profile and each channel. LPP applies an algorithm to detect the last range where the lidar signal is modulated by the atmosphere. These values are used in later algorithms, such as layer-mask and automatic bias correction.
* `Pressure_Ground_Level (time_avg_L1)`: Atmospheric pressure at site level (in Pascals).
* `range (range)`: Range values of the lidar profiles (in meters).
* `Range_Bkg_start_L1 (time_avg_L1, channels)`: Start range used for background correction in each averaged profile and channel (in meters).
* `Range_Bkg_stop_L1 (time_avg_L1, channels)`: Stop range used for background correction in each averaged profile and channel (in meters).
  <!-- \* `Range_Corrected_Lidar_Signal_L1 (time_avg_L1, channels, range)`:  Range corrected lidar signals. These signals has all the corrections as the time and spatial averaging set for this data level in the corresponding configuration file passed as third argument. -->
* `Raw_Lidar_Data_L1 (time_avg_L1, channels, range)`: Raw lidar data used in level 1. These signals include all corrections needed to produce the cloud mask—such as zero-bin and bias correction—as well as the time and spatial averaging configured for this data level.
* `Start_Time_AVG_L1 (time_avg_L1)`: Start time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Stop_Time_AVG_L1 (time_avg_L1)`: Stop time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Temperature_Ground_Level (time_avg_L1)`: Atmospheric temperature at site level (in Kelvins).
* `Zenith_AVG_L1 (time_avg_L1)`: Array with the zenith angle of each averaged profile (in degrees).

#### Group `Molecular_Data`
This group (`L1_Data/Molecular_Data`) contains the molecular profiles (extinction, backscattering, and concentration) and the radiosonde/model profiles (temperature and pressure) used for their calculation. The profiles are at the same resolution as the lidar signals, and the variables are:
* `LR_mol (single_value)`: Molecular lidar ratio (`8*pi/3` sr).
* `Molecular_Backscatter_<wl>nm (range)`: Array with the molecular backscatter profile ([m<sup>-1</sup> * sr<sup>-1</sup>]) for the `indxWL_PDL1` wavelength (or `Molecular_Backscatter` if wavelength metadata is unavailable).
* `Molecular_Extinction_<wl>nm (range)`: Array with the molecular extinction profile ([m<sup>-1</sup>]) for the `indxWL_PDL1` wavelength (or `Molecular_Extinction` if wavelength metadata is unavailable).
* `N_mol (range)`: Array with the molecular concentration ([-]), obtained from the temperature and pressure profiles.
* `Pressure_Pa (range)`: Array with the atmospheric pressure profile ([Pa]) read from the radiosonde data, already at the same lidar resolution.
* `prMol (range)` and `pr2Mol (range)`: Uncorrected and range-corrected simulated molecular lidar signal profiles.
* `range (range)`: Range values (in meters) corresponding to the molecular profiles.
* `Temperature_K (range)`: Array with the atmospheric temperature profile ([K]) read from the radiosonde data, already at the same lidar resolution.

## NetCDF's File Produced for Data Level 2

The `lpp2` module produces a copy of the NetCDF file created by `lpp1`, adding the results of this data level in the sub-group called `L2_Data`.

### Dimensions

This module adds a new dimension related to the lidar ratios used in the inversion. The dimensions in this sub-group are:

```
time_avg_L2
LRs
range
channels
```

As in the `L1_Data` sub-group, the `time_avg_L2` dimension is averaged using data from level 0, so it may differ from the `time_avg_L1` dimension in data level 1.
`lpp2` supports inverting one or multiple elastic channels in a single run via `indxWL_PDL2` in the configuration file passed as the third argument. Each inverted channel produces wavelength-labeled aerosol optical variables with dimensions (`time_avg_L2`, `LRs`, `range`).

### Variables

The `L2_Data` sub-group data variables can be observed in the next figure.

 ![NC_File_PDL2](./Docs/Figures/NC_File_PDL2.png "NC File PDL2")

The main variables in `L2_Data` (in alphabetical order) are described below, with the dimensions of each shown in parentheses (where `<wl>` is the channel wavelength in nm, e.g., `532`):

* `Aerosol_Backscatter_<wl>nm_LR (time_avg_L2, LRs, range)`: Aerosol backscattering profiles for each channel selected in `indxWL_PDL2` and each lidar ratio in `LRs`.
* `Aerosol_Extinction_<wl>nm_LR (time_avg_L2, LRs, range)`: Aerosol extinction profiles for each channel selected in `indxWL_PDL2` and each lidar ratio in `LRs`.
* `AngstromExp_355nm_532nm (time_avg_L2, range)`: Ångström exponent profile between 355 nm and 532 nm (saved when both wavelengths are inverted).
* `AOD_LR_<wl>nm (time_avg_L2, LRs)`: Aerosol optical depth obtained by integrating the aerosol extinction profile across the `range` dimension.
* `Azimuth_AVG_L2 (time_avg_L2)`: Array with the azimuth angle of each averaged profile (in degrees).
* `Center_of_Mass (time_avg_L2)`: Aerosol layer center of mass height (in meters).
* `Fernald_smooth_bins (channels)`: Number of points averaged in the elastic lidar signal prior to applying the inversion. One value per channel.
* `LRs (LRs)`: Lidar ratios used in the inversion. The values are set in the configuration file under the variable `LR`.
* `MaxRangeAnalysis (time_avg_L2, channels)`: Maximum range of analysis for each averaged profile and channel (in meters).
* `range (range)`: Range values of the L2 profiles (in meters).
* `Range_Corrected_Lidar_Signal_L2 (time_avg_L2, channels, range)`: Range-corrected lidar signals used in level 2 (with all L1/L2 corrections and time/spatial averaging applied).
* `Ref_Range_ASL_m (time_avg_L2)`: Reference altitude above sea level used for the inversion (in meters).
* `Start_Time_AVG_L2 (time_avg_L2)`: Start time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Stop_Time_AVG_L2 (time_avg_L2)`: Stop time expressed in elapsed seconds since the epoch (1 January 1970), also referred to as UNIX time.
* `Zenith_AVG_L2 (time_avg_L2)`: Array with the zenith angle of each averaged profile (in degrees).

In addition, `L2_Data` can contain the subgroups `Molecular_Data` (molecular profiles for each inverted channel), `Error_Data_Set` (when `MonteCarlo_N_SigSet_Err >= 1`), and `AERONET_Data` / `LIDAR_AERONET_synergy` (when AERONET data is available).

### Group Attributes

The essential metadata for the L2 inversion are stored here:

* `Averaged_Profiles_L2`: Number of profiles averaged to produce the L2 data.
* `Inversion_Method`: Inversion method applied (`FERNALD` or `DIGIROLAMO`).
<!-- * `indxChannel_for_Fernald_inv`: Index number (started from 0) of the channel used to process Fernald inversion. This value is taken from the configuration file and passed as a third argument to `lpp2` in the variable `indxWL_PDL2`.
* `Wavelength_Inverted`: Wavelength inverted in nanometers.
* `Ref_Range`: Range used as a reference in the Fernald inversion. It must be located in the purest molecular range. This is the distance from the lidar line of sight (not altitude).
* `R_ref`: Backscatter ratio at reference altitude (`Ref_Range`) used in the inversion. This value is taken from the configuration file and passed as a third argument to this module in the variable `R_ref`.   -->
  
# Using LPP in Windows 10/11 OS:
In this section, you will find step-by-step instructions for using LPP on Windows 10/11.
## Step 1: Install Windows Subsystem for Linux (WSL)
The easiest way to install it is via the Microsoft Store. Open it and search for "Ubuntu" in the search bar; you will see something like this:

![Microsoft_Store_Ubuntu_22](./Docs/Figures/Microsoft_Store_Ubuntu.PNG "Microsoft_Store_Ubuntu_22")

Just press the install button and follow the instructions. Usually, you will have to restart your computer.
This will create an Ubuntu environment inside Windows, allowing you to use its capabilities as if they were native. Once installed, you can check if there is a virtual partition visible in Windows File Explorer. It will look like the next figure:

![WSL_en_Explorador](./Docs/Figures/WSL_en_Explorador.PNG "WSL_en_Explorador")

LPP must be copied into this partition in order to run correctly, so once you download it from the GitHub page (https://github.com/juanpallotta/LPP), uncompress it and copy the LPP folder into this virtual partition. For simplicity, it is strongly recommended to copy the LPP folder inside your user folder, located at `/home/<USER_NAME>`. For instance, in the previous image, LPP can be copied to the folder `/home/juan/LPP/`.

Running LPP involves modifying the configuration file (a plain text file) and executing it in a terminal. You can use the text editor of your preference to configure LPP and WSL to run it. 
Here we explain how to accomplish this using Visual Studio Code (VS Code), a powerful tool in which you can perform all tasks in one place within a highly configurable environment.

## Step 2: Install Visual Studio Code
### On Windows  
1. Visit the Visual Studio Code download page: https://code.visualstudio.com/
2. Download the installer for Windows (64-bit or 32-bit based on your system).
3. Run the downloaded `.exe` file.
4. Follow the installation wizard:
5. Accept the license agreement.
6. Select the installation location.
7. Choose additional options (e.g., creating a desktop shortcut, adding to PATH).
8. Click Install and wait for the process to complete.
9. Launch VS Code after installation or via the desktop shortcut.

### On Linux
Open your terminal and run the following commands based on your distribution:

#### For Debian/Ubuntu-based systems:
```bash
sudo apt update
sudo apt install software-properties-common apt-transport-https wget
wget -q https://packages.microsoft.com/keys/microsoft.asc -O- | sudo apt-key add -
sudo add-apt-repository "deb [arch=amd64] https://packages.microsoft.com/repos/vscode stable main"
sudo apt update
sudo apt install code
```

#### For Red Hat/Fedora-based systems:
```bash
sudo rpm --import https://packages.microsoft.com/keys/microsoft.asc
sudo sh -c 'echo -e "[code]\nname=Visual Studio Code\nbaseurl=https://packages.microsoft.com/yumrepos/vscode\nenabled=1\ngpgcheck=1\ngpgkey=https://packages.microsoft.com/keys/microsoft.asc" > /etc/yum.repos.d/vscode.repo'
sudo dnf check-update
sudo dnf install code
```

#### Manual Installation
1. Download the `.deb` or `.rpm` package from Visual Studio Code's website.
2. Install it using your package manager.
3. Run in a terminal:
```bash
sudo dpkg -i <file>.deb  # Debian-based systems
sudo rpm -i <file>.rpm   # Red Hat-based systems
```

### On macOS
1. Download the latest `.dmg` file from the Visual Studio Code website.
2. Open the `.dmg` file and drag the Visual Studio Code icon into the Applications folder.
3. Open VS Code from the Applications folder or via Spotlight search.

## Step 3: Install WSL extension in Visual Studio Code
Go to the Extensions tab on the panel in Visual Studio Code (mark 1 in the image below).

![VSCode_install_WSL_extension](./Docs/Figures/VSCode_install_WSL_extension.PNG "VSCode_install_WSL_extension")

Find the search bar and type "WSL" into it. From the results, select the first option; it should match what you see in the previous image. Once selected, find and click the "Install" button (mark 3 in the previous figure). Done.
This extension provides access to the WSL environment installed in Step 1 of this section, where the LPP files must be copied.
The next step is to open the LPP folder with VS Code. This is done by pressing “>< Connect to…” on the welcome page of VS Code (see next figure).


![VSCode_Connect_to](./Docs/Figures/VSCode_Connect_to.PNG "VSCode_Connect_to")

A pop-up panel will appear in the upper middle area of the screen with various connection options. Click on the “Connect to WSL” option (see next figure).

![VSCode_Connect_to_WSL](./Docs/Figures/VSCode_Connect_to_WSL.png "VSCode_Connect_to_WSL")

After a few seconds, VSCode will be connected to the WSL partition. The lower-left corner will look like what is shown in the next figure:

![VSCode_WSL_connected](./Docs/Figures/VSCode_WSL_Connected.png "VSCode_WSL_connected")

The next and last step is just to press “Open Folder…” from the main page, and the WSL partition with the /LPP/ folder will be able to be opened.

![VSCode_open_WSL_Folder](./Docs/Figures/VSCode_open_WSL_Folder.png "VSCode_open_WSL_Folder")


