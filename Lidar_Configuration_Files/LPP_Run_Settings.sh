#!/bin/bash

# ---------------------------- EDIT CONFIGURATION START HERE
# DATA LEVEL TO PRODUCE IN THE RUN - "yes"/"no"
L0="no"
L1="yes"
L2="yes"

#* ABSOLUTE PATHS!!!
#* DO NOT USE SPACES!!!! 

# PATH_IN="/mnt/c/lidarData/Potenza/licel_raw/"
# PATH_IN="/mnt/c/lidarData/Granada/20230214_nCh62/RS_20230214_0925/"

# PATH_IN="/mnt/c/lidarData/Argentina/Pilar/2019_BB/20190902/data/"

# PATH_IN="/mnt/c/lidarData/SPU/2020/20200619/data/"
# PATH_IN="/mnt/c/lidarData/SPU/2020/20200721/data"
# PATH_IN="/mnt/c/lidarData/SPU/2020/20200129/data"
# PATH_IN="/mnt/c/lidarData/SPU/2020/20200925/data"

# PATH_IN="/mnt/Disk-1_8TB/Bolivia/20240912/2024_09_12_HR0855_A90_data_2CH_L0.nc"
# PATH_IN="/mnt/Disk-1_8TB/Bolivia/20240913/2024_09_13_L0.nc"
# PATH_IN="/mnt/Disk-1_8TB/Bolivia/licel/2026_08_03/data/"
# PATH_IN="/mnt/Disk-1_8TB/Bolivia/datosKenzo_tot_sig/Data_L0_Bolivia_total_signal/2024_09_13/2024_09_13_10hh40mm_to_11hh10mm/2024_09_13_L0.nc"
# PATH_IN="/mnt/Disk-1_8TB/Bolivia/datosKenzo_tot_sig/Data_L0_Bolivia_total_signal/2024_09_13/2024_09_13_11hh10mm_to_11hh35mm/2024_09_13_L0.nc"
PATH_IN="/mnt/Disk-1_8TB/Bolivia/datosKenzo_tot_sig/Data_L0_Bolivia_total_signal_overlap/2024_09_13/2024_09_13_10hh40mm_to_11hh10mm/2024_09_13_L0.nc"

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
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_SPU.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_SPU.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_SPU.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Brazil_Rio.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Manaus.conf"
# ! GRANADA - ALHAMBRA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Granada.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Granada.conf"
# ! POTENZA - MUSA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Potenza.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Potenza.conf"
# ! ARGENTINA
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_MiniLidar.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Pilar.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_AER.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_AER.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_BAR.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_COMR.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Pilar_2019_AgoSep.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_MiniLidar.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Hector.conf"

# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_BAR_CALBUCO.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_NQN_CALBUCO.conf"
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Argentina_AER_CALBUCO.conf"
#! BOLIVIA
FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_Bolivia.conf"
#! MULTIANGLE
# FILE_CONF="/home/juan/LPP/Lidar_Configuration_Files/analysisParameters_multRam.conf"
