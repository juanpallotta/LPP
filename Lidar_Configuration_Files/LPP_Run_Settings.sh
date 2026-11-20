#!/bin/bash

# ---------------------------- EDIT CONFIGURATION START HERE
# DATA LEVEL TO PRODUCE IN THE RUN - "yes"/"no"
L0="yes"
L1="yes"
L2="yes"

#* ABSOLUTE PATHS!!!
#* DO NOT USE SPACES!!!! 

# PATH_IN="/mnt/Disk-1_8TB/Pappalardo_2004/"

# PATH_IN="/mnt/Disk-1_8TB/Argentina/Cordoba/2024/_chimsur/20240726/data/"

# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2018/20180830/day/data/"
# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2020/20200619/data/"
PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2018/20180718/data/"
# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2020/20200712/data/"
# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2020/20200531/data/"
# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/2017/2017_09_04_dt/LPP_2017_09_04_dt/"

# PATH_IN="/mnt/Disk-1_8TB/Brazil/Manaus/2011/07/15/"

# PATH_IN="/mnt/Disk-1_8TB/Brazil/SPU/paperGabriel/20240913/data/"

# CONFIGURATION FILES
# ! SIMULATIONS
# ! LPP SIMULATION
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_LPP_simulation.conf"
# ! HOLGER
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Holger.conf"
# ! PAPPALARDO 2004
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Pappalardo.conf"
# ! CHILE
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_ChileSN.conf"
# ! COLOMBIA 
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Medellin.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Cali.conf"
# ! BRAZIL
FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_SPU.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Brazil_Rio.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Manaus.conf"
# ! GRANADA - ALHAMBRA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Granada.conf"
# ! POTENZA - MUSA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Potenza.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Potenza.conf"
# ! ARGENTINA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_MiniLidar.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Pilar.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_AER.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_BAR.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_COMR.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Pilar_2019_AgoSep.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Hector.conf"

# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_BAR_CALBUCO.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_NQN_CALBUCO.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_AER_CALBUCO.conf"
# ! BOLIVIA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Bolivia.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Bolivia_Ch15_Ceilometro.conf"
# ! MULTIANGLE
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_multRam.conf"
