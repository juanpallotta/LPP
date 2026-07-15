
# Tasks

Your task is to run statistical analyses on the provided atmospheric lidar database, following the configuration specified in stats_config.conf file (located in this folder).

A path to a mother folder containing the database is provided in the stats_config.conf. Inside this folder, a collection of subfolders, where each folder correspond to an specific day of data, and their name is formatted as YYYYMMDD_LPP_OUT. Inside each folder YYYYMMDD_LPP_OUT there is a NetCDF file with the data.

You have to read the variables described in the configuration file located in each NETCDF (for all the days) file and perform statistical analysis described in the configuration file. Since the variables could be multidimensional, the configuration file describes across wich dimension(s) to aggregate (stat) and across wich dimension(s) to plot (plot).

# Configuration file

The character "#" represent the start of a comment.

These are the variables located in the configuration plot:

- 'Input_Path': Path to the mother folder with the measurements days 'YYYYMMDD_LPP_OUT'.
- 'Output_Path': Path to the folder where the outputs should be saved. If the folder does not exist, create it. Inside this folder, you should find the plots and statistics files.
- 'timeframe_stats': timeframe for aggregation, can be 'monthly', 'weekly', 'daily', 'seasonal' or 'yearly'. It can be selected more than one, in wich all the plots must be generated. E.g.: 'monthly', 'weekly'.
- '# Variable [NUMBER]': E.g. '# Variable 1'. Mark the start of the variable configuration analysis.
- 'Variable': Path to the variable in the NetCDF file. E.g. 'L2_Data/Angstrom_Exp_532nm'.
- 'Dimensions': dimensions of the variable. E.g. 'time_avg_L2, range'.
- 'DimStat': dimension across wich to aggregate. E.g. 'time_avg_L2'.
- 'Stats': Statistics to compute, can be 'mean', 'median', 'std'.
- 'PlotDim': Dimension across wich to plot. E.g. 'range'.
- 'PlotMaxDim': Maximum value of the dimension across wich to plot. E.g. '15000'. If it is not provided, define it automatically.
- 'Slice3Dim': dimension across wich to slice. Only used for 3 dimensional variables, not mandatory for 2 or less dimensional variables. E.g. 'LRs'.
- 'Slice3Value': value across wich to slice. Only used for 3 dimensional variables, not mandatory for 2 or less dimensional variables. If this value does not exist, take the closer one to 50. E.g. '50'.
- 'PlotType': Type of plot to generate, can be 'line', 'scatter', 'histogram', 'box', 'violin', 'heatmap', 'contour', 'contourf', 'surface', 'bar'. It is possible to select more than one by sepparate them with commas: 'line', 'box'.
If 'PlotType = histogram' plot as legend the total number of values used to compute the histogram.
If 'PlotType = box' plot as legend the reference about in which color represent the mean, wich the median and wich the outliers. Set the legend always in the upper-right corner.

**Note 1: About single dimension variables**: When the variable has only one dimension, 'DimStat' is equal to 'PlotDim'. This happens when these dimensions are time-dimensions, like 'time_LIDAR' or 'time_avg_L2' or whathever with 'time' string in its name. In this sense the statistics are computed along 'DimStat' and the values are aggregated according to 'timeframe_stats'. Then plot the 'Variable' along 'PlotDim' for each time cluster set in the 'timeframe_stats' (e.g. 'weekly', 'monthly', etc.). In the plots, the x-axis is going to be a time dimension agregated based on 'timeframe_stats'. Take the timing values (in Unix time) located in the same group where the variable is placed and convert it to a human readable format. For this variable, DO NOT CREATE A PLOT for each timeframe_stats, but one plot for each variable across all the times in the database. Usually, the database has a year of data, so the x-axis should be aggregated based on 'timeframe_stats' clusters.

**Note 2: Special cases**: The variable wich its name starts with "Aerosol_Backscatter_" could be located in the group "/L2_Data/LIDAR_AERONET_synergy/" or in the "/L2_Data/" group, but you dont have to plot the two variables. Here is the procedure: If the group "/L2_Data/LIDAR_AERONET_synergy/" exists, plot it. If it does not exist, plot the one in the "/L2_Data/" group. Another way to say the same: only plot the variables "/L2_Data/Aerosol_Backscatter_<XXX>nm_LR" (where <XXX> is a number) only if the group "/L2_Data/LIDAR_AERONET_synergy/" does not exist.

Save only one NetCDF file with all the information, not a single file for each aggregated timeframe.

If there are more than one variable set to plot their stats that starts with the "Aerosol_Backscatter_" string in its name, only one must be plotted one of them

Each variable starts with '# Variable' in the config file.

If the dimensions read in the NETCDF file does not match the dimensions read in the config file, skip it and print a warning message.

For all the plots, adjust the axis limits in order to make the plot more convenient to see.

If a variable is not present in the NETCDF file, skip it and print a warning message. So, check for the existence of the variable before to move forward.

An example of a configured variable could be:

# Variable 1
Variable     = L2_Data/AngstromExp_355nm_532nm
Dimensions   = time_avg_L2, range
DimStat      = time_avg_L2
Stats        = mean, std
PlotDim      = range
PlotMaxDim   = 20000

**This mean**: Take the variable 'Variable', aggregate it along 'DimStat' and compute the statistics 'Stats'. Then plot the 'Variable' along 'PlotDim'.
If 'PlotDim' is 'range', then the plot should be a line plot with the range on the x-axis and the statistics on the y-axis.

# Variable 2
Variable     = L2_Data/Aerosol_Backscatter_355nm_LR
Dimensions   = time_avg_L2, LRs, range
DimStat      = time_avg_L2
Stats        = mean, std
PlotDim      = range
PlotMaxDim   = 20000
Slice3Dim    = LRs
Slice3Value  = 50

**This mean**: Take the variable 'Variable', select the value 'Slice3Value' along 'Slice3Dim' and aggregate it along 'DimStat'. Compute the statistics 'Stats'. Then plot the 'Variable' along 'PlotDim'.
If 'PlotDim' is 'range', then the plot should be a line plot with the range on the x-axis and the statistics on the y-axis.

# Variable 3
Variable = L2_Data/Center_of_Mass
DimStat  = time_avg_L2
Stats    = mean, std
PlotDim  = time_avg_L2
PlotType = "line"

**This mean**: Take the variable 'Variable', aggregate it along 'DimStat' and compute the statistics 'Stats'. Then plot the 'Variable' along 'PlotDim'.
If 'DimStat' is equal to 'PlotDim', then the statistics are computed along 'DimStat', and the 'DimStat' is the x-axis and the statistics are the y-axis.

# Plot

# Plot colors:

- If the variable contain the string "355nm", plot it in blue.
- If the variable contain the string "532nm", plot it in green.
- If the variable contain the string "355nm" and "532nm", plot it in "violet".

# Axis Limits:

- If the variable has the "Angstrom" string in its name, then the y-axis limit must be set between [-5, 5] in the plot
- If the 'PlotDim = range', put it in the vertical axis (y-axis).

# Data Filtering

- If the variable has "LR" string in its name, then filter the values:
  - >100
  - <25
- If the variable has "Center_of_Mass" in its name, then filter the values:
  - <0
