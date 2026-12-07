
# General considerations for the plotting variables

- Make a Python script that can read a NetCDF file and plot the data from it. Name it plot_LPP.py.
- The plots must be saved as PNG files.
- The Python script must receive the path to the NetCDF file as the first argument to the Python script.
- The folder where the PNG files must be saved must be passed as the second argument to the Python script. Create this folder if it does not exist, and the name should be "LPP_OUT".
- A netcdf file example is located in the same folder as this script (@file:20251118_L0_L1_L2.nc).
- Some variables are located in groups, which must be checked if the group exist before to proceed. Check first if the group exists, and if it does, then check if the variable exists.
- If the variable "range" must be used in an axis, limit the range using the 'PlotMaxDim' configuration parameter. If 'PlotMaxDim' is not provided, make it as maximum range as 20000 meters.
- The time variable (it could be "Start_Time_AVG_L1", "Stop_Time_AVG_L1", "Start_Time_AVG_L2" or "Stop_Time_AVG_L2") must be converted to human-readable time. Also, left it in UTC time, as it is the time of the data read from the netcdf file. The time variable is a vector and contain the time in Unix-time.
- If some variable in a 2D plot have values that are too large, try to adjust the scale of the plot to show the data better.

# PLOTS

Some variables has its wavelength in the name, for example "Aerosol_Extinction_355nm_LR", "Aerosol_Extinction_532nm_LR" and "Aerosol_Extinction_1064nm_LR". In this case, you can use the wavelength in the name to determine the color of the plot. In this prompt file, these wavelengths are represented as <X> or similar.
For all the variables:

## About the Wavelengths and the colors to plot

- If the wavelength to plot is 355 nm (or closer number), plot it in blue.
- If the wavelength to plot is 532 nm (or closer number), plot it in green.
- If the wavelength to plot is 1064 nm (or closer number), plot it in red.

## Data level 1 plots

### Plots the variables inside the "L1_Data" group. Before to start, check if this group exists

#### Layer Mask

- Plot type: color map.
- Variable to plot: "L1_Data/Layer_Mask".
- Dimensions of the variable: time_avg_L1, range
- x-axis: mean value between the variables "L1_Data/Start_Time_AVG_L1" and "L1_Data/Stop_Time_AVG_L1", which are vectors and contain the time in Unix-time. Convert it to human-readable time. The x-label must be "Time (UTC)".
- Draw the grid lines of the plot.
- y-axis: variable "/L1_Data/range", which is a vector and contain the range in meters. The y-label must be "Range (meters)". The y-label must be "Range [m]".
- The title of the plot must be formed by two rows:
    The first row must be "Layer Mask (L1)", and the second row "Start time: <t_start> - Stop time: <t_stop> UTC - Wavelength: <w> nm", where:
        <t_start>: First value of "/L1_Data/Start_Time_AVG_L1".
        <t_stop>: Last value of "/L1_Data/Stop_Time_AVG_L1".
        <w>: Value of "/L1_Data/Wavelengths" corresponding to the index "/L1_Data/indxChannel_for_Layer_Mask".
- The values of the matrix "/L1_Data/Layer_Mask" are binary (0 and 1), where 1 is cloud and 0 is clear sky. Use a colormap that highlights the clouds.
- Save the plot as a PNG file and name it as "YYYYMMDD_Layer_Mask.png", where YYYY is the year, MM is the month and DD is the day.

#### Raw Lidar Data L1

- Plot type: color map.
- Variable to plot: "L1_Data/Raw_Lidar_Data_L1".
- Dimensions of the variable: time_avg_L1, channels, range
- x-axis: mean value between the variables "L1_Data/Start_Time_AVG_L1" and "L1_Data/Stop_Time_AVG_L1", which are vectors and contain the time in Unix-time. Convert it to human-readable time. The x-label must be "Time (UTC)".
- y-axis: variable "/L1_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- The title of the plot must be formed by two rows: The first row must be "Raw Lidar Data (L1) @ <w> nm", and the second row "Start time: <t_start> - Stop time: <t_stop> UTC", where:
        <t_start>: First value of "/L1_Data/Start_Time_AVG_L1".
        <t_stop>: Last value of "/L1_Data/Stop_Time_AVG_L1".
        <w>: Value of "/Wavelengths" corresponding to the index "/L1_Data/indxChannel_for_Raw_Lidar_Data_L1".
- Use the "jet" colormap.
- Save the plot as a PNG file and name it as "YYYYMMDD_Raw_Lidar_Data_L1.png", where YYYY is the year, MM is the month and DD is the day.

## Data level 2 plots

### Plots the variables inside the "L2_Data" group. Before to start, check if this group exists

#### Angstrom Exponent

Check first if the variable "L2_Data/AngstromExp_355nm_532nm" exists. If it does not exist, skip this plot.

- Plot type: 2D plot
- Variable: "L2_Data/AngstromExp_355nm_532nm"
- Dimensions of the variable: time_avg_L2, range
- x-axis: Variable "L2_Data/AngstromExp_355nm_532nm" values. Limit the x-ranges between -5 and 5. The x-label must be "Angstrom Exponent 355-532 nm".
- y-axis: Variable "/L2_Data/range". Limit the y-ranges between 0 and 7000. The y-label must be "Range (m)".
- Plot only one profile, corresponding to the middle profile of the time_avg_L2 dimension.
- The title must be formed by two rows. The first row must be "Angstrom Exponent". The second row must be "<t_start> - <t_stop> UTC", where:
        <t_start>: Element of the array "/L2_Data/Start_Time_AVG_L2" corresponding to the profile plotted.
        <t_stop>: Element of the array "/L2_Data/Stop_Time_AVG_L2" corresponding to the profile plotted.
- Draw a grid, and make the line corresponding to x=0 black and thiker.
- Save the plot as a PNG file and name it as "YYYYMMDD_Angstrom_Exponent_355_532nm.png", where YYYY is the year, MM is the month and DD is the day.

#### Center of mass

Check first if the variable "L2_Data/Center_of_Mass" exists. If it does not exist, skip this plot.

- Plot type: 2D plot
- Variable: "L2_Data/Center_of_Mass"
- Dimensions of the variable: time_avg_L2
- x-axis: Mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which are vectors and contain the time in Unix-time. Convert it to human-readable time. The x-label must be "Time (UTC)".
- y-axis: variable "L2_Data/Center_of_Mass" values. The y-label must be "Center of Mass".
- The title must be formed by two rows. The first row must be "Center of Mass @ 532 nm". The second row must be "<t_start> - <t_stop> UTC", where:
        <t_start>: First value of "/L2_Data/Start_Time_AVG_L2".
        <t_stop>: Last value of "/L2_Data/Stop_Time_AVG_L2".
- Save the plot as a PNG file and name it as "YYYYMMDD_Center_of_Mass.png", where YYYY is the year, MM is the month and DD is the day.

#### Range Corrected Lidar Signal L2

- Plot type: colormap
- Variable: "L2_Data/Range_Corrected_Lidar_Signal_L2"
- Dimensions of the variable: time_avg_L2, channels, range
- x-axis: Mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which are vectors and contain the time in Unix-time. Convert it to human-readable time. The x-label must be "Time (UTC)".
- y-axis: variable "/L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- The title must be formed by two rows. The first row must be "Range Corrected Lidar Signal (L2) @ <w> nm". The second row must be "Start time: <t_start> - Stop time: <t_stop> UTC", where:
        <t_start>: First value of "/L2_Data/Start_Time_AVG_L2".
        <t_stop>: Last value of "/L2_Data/Stop_Time_AVG_L2".
        <w>: Value of "/Wavelengths" (located in the root of the NetCDF file) corresponding to the index "/L2_Data/indxChannel_for_Fernald_inv".
- Use the "jet" colormap.
- Save the plot as a PNG file and name it as "YYYYMMDD_Range_Corrected_Lidar_Signal_L2.png", where YYYY is the year, MM is the month and DD is the day.

#### AERONET AOD vs Lidar AOD & Angstrom Exponent. Plots from the group "L2_Data/AERONET_Data" and "L2_Data/LIDAR_AERONET_synergy"

All the plots inside this section only applies if the group "L2_Data/AERONET_Data" and "L2_Data/LIDAR_AERONET_synergy" exists. If not, skip all the plots of this section.

In this plot, it is going to be formed by a 3 figures with a 2D plot each one. The 3 figures are going to be organized in a 3 rows x 1 column grid. All the figures will be a 2D plots, each one described as following:

Figure 1: Row=1, Col=1. It must contain two plots. 

The first plot of figure 1 must be:

- Plot type: 2D plot
- Variable: "L2_Data/AERONET_Data/AERONET_AOD_<X>nm_at_LidarTime"
- Dimensions: time_LIDAR
- x-axis: mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which both are a vector and contain the time in Unix-time and in UTC time (do not convert it to local time). The x-label must be "Time (UTC)".
- y-axis: variable "L2_Data/AERONET_Data/AERONET_AOD_<X>nm_at_LidarTime". The y-label must be "AOD at <w> nm [dimensionless]", where <w> is the wavelength in nm corresponding to the variable "L2_Data/AERONET_Data/AERONET_AOD_<X>nm_at_LidarTime". Limits y-lim axis between 0 and a 50% higher than the maximun value.
- The title of the plot must be formed by two rows. The first row must be "AERONET AOD vs Lidar AOD at <X> nm". The second row must be "Start time: <t_start> - Stop time: <t_stop> UTC", where:
        <t_start>: First value of "L2_Data/Start_Time_AVG_L2".
        <t_stop>: Last value of "L2_Data/Stop_Time_AVG_L2".
        <w>: Value of "Wavelengths", same value of <X> in the "AERONET_AOD_<X>nm_at_LidarTime" variable name.

In the same figure 1, there must be another plots:

- Plot type: 2D plot
- Variable: "L2_Data/LIDAR_AERONET_synergy/AOD_Lidar_<X>nm_vs_AERONET"
- Dimensions: time_LIDAR
- x-axis and y-axis are the same described in the previous plot.
- y-axis limits is the same than the previous plot.

- Draw the grid lines.
- Add the legend describing each variable and its wavelengths.

Figure 2: Row=2, Col=1. It must contain only one plot:

- Plot type: 2D plot
- Variable: "L2_Data/LIDAR_AERONET_synergy/LR_inv_<X>nm"
- Dimensions: time_LIDAR
- x-axis: mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which both are a vector and contain the time in Unix-time and in UTC time (do not convert it to local time). The x-label must be "Time (UTC)"
- y-axis: variable "L2_Data/LIDAR_AERONET_synergy/LR_inv_<X>nm". The y-label must be "LR @ <w> nm" where <w> is the value of the variable "L2_Data/LIDAR_AERONET_synergy/LR_inv_<X>nm" corresponding to the index "X". Limits the ranges between 0 and 100.
- Add the legend.

Figure 3: Row=3, Col=1. It must contain three plots:

- Plot type: 2D plot.
- Variable: "L2_Data/AERONET_Data/AERONET_Angs_<xxx>-<yyy>nm_at_LidarTime"
- Dimensions: time_LIDAR
- x-axis: mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which both are a vector and contain the time in Unix-time and in UTC time (do not convert it to local time). The x-label must be "Time (UTC)"
- y-axis: "L2_Data/AERONET_Data/AERONET_Angs_<xxx>-<yyy>nm_at_LidarTime". The y-label must be "Angstrom Exponent at <xxx>-<yyy> nm [dimensionless]". The <X> value of the wavelengths of the variables "L2_Data/LIDAR_AERONET_synergy/LR_inv_<X>nm" must be inside the limits of <xxx> and <yyy>. Limits the ranges between 0 and 2.
- Draw the grid lines.

#### Aerosol Backscatter (from the synergy) color map

- Plot type: colormap
- Variable: "L2_Data/LIDAR_AERONET_synergy/Aerosol_Backscatter_<XXX>nm_synergy"
- Dimensions: time_LIDAR, range
- x-axis: mean value between the variables "L2_Data/Start_Time_AVG_L2" and "L2_Data/Stop_Time_AVG_L2", which both are a vector and contain the time in Unix-time and in UTC time (do not convert it to local time). The x-label must be "Time (UTC)"
- y-axis: variable "L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]"
- The title must be formed by two rows. The first row must be "Aerosol Backscatter @ <XXX> nm". The second row must be "Start time: <t_start> - Stop time: <t_stop> UTC", where:
        <t_start>: First value of "L2_Data/Start_Time_AVG_L2".
        <t_stop>: Last value of "L2_Data/Stop_Time_AVG_L2".
        <XXX>: Value taken from the name variable "L2_Data/LIDAR_AERONET_synergy/Aerosol_Backscatter_<XXX>nm_synergy".
- Use the "jet" colormap.
- Save the plot as a PNG file and name it as "YYYYMMDD_Aerosol_Backscatter_<XXX>nm_synergy.png", where YYYY is the year, MM is the month and DD is the day.

#### Aerosol Backscatter (from the synergy) 2D plot

- Plot type: 2D plot.
- Variable: "L2_Data/LIDAR_AERONET_synergy/Aerosol_Backscatter_<XXX>nm_synergy"
- Dimensions: time_LIDAR, range
- x-axis: A slice of the variable in the "time_LIDAR" dimension corresponding to the middle point. The x-label must be "Aerosol Backscatter profile [1/m/sr]"
- y-axis: variable "L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- Plot only one profile, corresponding to the middle profile of the "time_LIDAR" dimension.
- The title must be formed by two rows. The first row must be "Aerosol Backscatter @ <XXX> nm". The second row must be "<t_start> - <t_stop> UTC", where:
        <t_start>: Element of the array "/L2_Data/Start_Time_AVG_L2" corresponding to the profile plotted.
        <t_stop>: Element of the array "/L2_Data/Stop_Time_AVG_L2" corresponding to the profile plotted.
        <XXX>: Value taken from the name variable "L2_Data/LIDAR_AERONET_synergy/Aerosol_Backscatter_<XXX>nm_synergy".

#### Aerosol Backscatter 2D plot

This plots are made when the group "L2_Data/LIDAR_AERONET_synergy" does not exist.

- Plot type: 2D plot.
- Variable: "L2_Data/Aerosol_Backscatter_<XXX>nm_LR" for all the <XXX>, where <XXX> corresponds to wavelengths under analysis.
- Dimensions: time_LIDAR, LRs, range
- x-axis: A slice of the variable in the "time_LIDAR" dimension corresponding to the middle point. The x-label must be "Aerosol Backscatter profile [1/m/sr]"
- y-axis: variable "L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- The title must be formed by two rows. The first row must be "Aerosol Backscatter @ <XXX> nm". The second row must be "<t_start> - <t_stop> UTC", of the slice time dimension taken for the x-axis:
        <t_start>: Element of the array "/L2_Data/Start_Time_AVG_L2" corresponding to the profile plotted.
        <t_stop>: Element of the array "/L2_Data/Stop_Time_AVG_L2" corresponding to the profile plotted.
        <XXX>: Value taken from the name variable "L2_Data/LIDAR_AERONET_synergy/Aerosol_Backscatter_<XXX>nm_synergy".

### Aerosol extinction and backscatter profiles. Plots from the group "/L2_Data/"

Create this plots only if the group "L2_Data/LIDAR_AERONET_synergy" does not exist.

- Plot type: 2D plot.
- Variable: "L2_Data/Aerosol_Backscatter_<XXX>nm"
- Dimensions: time_avg_L2, LRs, range
- x-axis: Array "L2_Data/Aerosol_Backscatter_<XXX>nm", corresponding to the middle element in the "time_avg_L2" dimension. Regarding the LRs dimension, plot the values corresponding to LR=50 (from the array /L2_Data/LRs) or, if it doesnt exist, the middle index of the "LRs" dimension.
- The x-label must be "Aerosol Backscatter profile [1/m/sr]".
- y-axis: variable "L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- Title: Same rules as for the "L2_Data/Aerosol_Backscatter_<XXX>nm_LR". Dont forget to put the LR value in the title.
- Draw the grid lines of the plot.
- Save the plot as a PNG file and name it as "Aerosol_Backscatter_<XXX>nm_LR<LL>.png", where the <LL> must be the LR value selected.

        <!-- - [2DPLOT] Variables "L2_Data/Aerosol_Backscatter_<X>nm" (dimensions: time_avg_L2, LRs, range): Only plot this variable if the group "/L2_Data/LIDAR_AERONET_synergy" does not exist.
        Use the "time_avg_L2" slice corresponding to the last argument of this script. 
        The LRs slice must be taken as the middle index of the "LRs" dimension.
        The y-axis must be taken from the variable "/L2_Data/range", which is a vector and contain the range in meters. 
        Draw the grid lines of the plot. 
        In the title, put the time in human-readable format and the LRs selected. Save the plot as a PNG file and name it as "Aerosol_Backscatter_<X>nm.png".  -->

        <!-- - [COLORMAP] Variable: "L2_Data/Aerosol_Backscatter_<X>nm". Only plot this variable if the group "/L2_Data/LIDAR_AERONET_synergy" does not exist.
        It is a 3D Matrix (time_avg_L2, LRs, range), and should be plotted as a colormap. For the plotting, follows the instruction of the variable "Cloud_Mask" in the group "L1_Data". Plot also its wavelenght, as it used in the instruction from the previous variables "L2_Data/Aerosol_Backscatter_<X>nm" and "L2_Data/Aerosol_Extinction_<X>nm". In the title, put the time in human-readable format and the LRs selected. 
        Save the plot as a PNG file and name it as "Aerosol_Backscatter_<X>nm_ColorMap.png". -->

### Aerosol backscatter profiles. Plots from the group "/L2_Data/"

Create this plots only if the variables "L2_Data/Aerosol_Backscatter_meanErrSet_<XXX>nm", "L2_Data/Aerosol_Backscatter_stdErrSet_<XXX>nm" exists.
This plot should be an error bar plot, with the mean value being "L2_Data/Aerosol_Backscatter_meanErrSet_<XXX>nm" and the error bars being "L2_Data/Aerosol_Backscatter_stdErrSet_<XXX>nm". This plot must be produced as the mean value and +- the standard deviation in shaded gray.

- Plot type: 2D plot.
- Variable: "L2_Data/Aerosol_Backscatter_meanErrSet_<XXX>nm" as the mean and "L2_Data/Aerosol_Backscatter_stdErrSet_<XXX>nm" as the standard deviation.
- Dimensions: time_avg_L2, range
- x-axis: Array "L2_Data/Aerosol_Backscatter_meanErrSet_<XXX>nm", corresponding to the mean value and "L2_Data/Aerosol_Backscatter_stdErrSet_<XXX>nm" as the standard deviation. The time dimension to plot must be the middle element in the "time_avg_L2" dimension.
- The x-label must be "Aerosol Backscatter profile +- 1 std [1/m/sr]".
- y-axis: variable "L2_Data/range", which is a vector and contain the range in meters. The y-label must be "Range [m]".
- Title: Same rules as for the "L2_Data/Aerosol_Backscatter_<XXX>nm_LR". Dont forget to put the LR value in the title. 
This is how to obtain the LR:
        - If the group "/L2_Data/LIDAR_AERONET_synergy" exists, the LR is taken from this group in the variable "/L2_Data/LIDAR_AERONET_synergy/LR_inv_<XXX>nm" and the index must be the middle one.
        - If the group "/L2_Data/LIDAR_AERONET_synergy" does not exist, the LR is 50 sr.
- Draw the grid lines of the plot.
- Save the plot as a PNG file and name it as "Aerosol_Backscatter_<XXX>nm_LR<LL>.png", where the <LL> must be the LR value selected.
