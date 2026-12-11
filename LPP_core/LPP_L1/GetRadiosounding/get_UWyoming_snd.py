import argparse
import urllib.request
import urllib.parse
from urllib.error import URLError, HTTPError
from bs4 import BeautifulSoup
from datetime import datetime
import os

import math

def haversine(lat1, lon1, lat2, lon2):
    R = 6371.0  # Earth radius in km
    dlat = math.radians(lat2 - lat1)
    dlon = math.radians(lon2 - lon1)
    a = math.sin(dlat / 2)**2 + math.cos(math.radians(lat1)) * math.cos(math.radians(lat2)) * math.sin(dlon / 2)**2
    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))
    return R * c

# ANSI Color Codes
CLR_RED = "\033[31m"
CLR_GREEN = "\033[32m"
CLR_MAGENTA = "\033[35m"
CLR_RESET = "\033[0m"

def print_error(msg):
    print(f"{CLR_RED}{msg}{CLR_RESET}")

def print_warning(msg):
    print(f"{CLR_MAGENTA}{msg}{CLR_RESET}")

def print_success(msg):
    print(f"{CLR_GREEN}{msg}{CLR_RESET}")

import threading
import sys
import time

class Spinner:
    def __init__(self, message="Downloading"):
        self.message = message
        self.spinner_cycle = ['|', '/', '-', '\\']
        self.running = False
        self.thread = None

    def __enter__(self):
        self.running = True
        self.thread = threading.Thread(target=self._spin)
        self.thread.daemon = True
        self.thread.start()
        return self

    def _spin(self):
        idx = 0
        while self.running:
            sys.stdout.write(f"\r{self.message} {self.spinner_cycle[idx]}")
            sys.stdout.flush()
            idx = (idx + 1) % len(self.spinner_cycle)
            time.sleep(0.1)

    def __exit__(self, exc_type, exc_val, exc_tb):
        self.running = False
        if self.thread:
            self.thread.join()
        sys.stdout.write("\r" + " " * (len(self.message) + 10) + "\r")
        sys.stdout.flush()

def gets_html(url, max_retries=1):
    for attempt in range(max_retries + 1):
        try:
            req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0 (Windows NT 6.1; Win64; x64)'})
            msg = "Downloading sounding data from server..." if attempt == 0 else "Retrying download from server..."
            with Spinner(msg):
                html = urllib.request.urlopen(req, timeout=15).read().decode("utf-8")
            if html:
                return html
        except HTTPError as e:
            if e.code not in (400, 404):
                print('The server couldn\'t fulfill the SOUNDING requested.')
                print('Error code: ', e.code)
        except URLError as e:
            print('We failed to reach the server.')
            print('Reason: ', e.reason)
        except Exception as e:
            print(f'Download error: {e}')
        if attempt < max_retries:
            print_warning("  Download failed. Retrying once more...")
            time.sleep(2)
    return ""

def load_acars_descriptions():
    desc_map = {}
    acars_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Airports_with_ACARS_Soundings.dat')
    if os.path.exists(acars_path):
        try:
            with open(acars_path, 'r', encoding='utf-8', errors='ignore') as f:
                f.readline()
                for line in f:
                    parts = line.strip().split('\t')
                    if len(parts) >= 7:
                        wmo = parts[2].strip()
                        if wmo.isdigit() and wmo != '0':
                            desc_map[wmo] = parts[6].strip()
        except Exception:
            pass
    return desc_map

def get_station_info_by_id(wmo_id, lidar_coords=None):
    dat_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'WMO_IDs.dat')
    acars_descs = load_acars_descriptions()
    station_info = {
        'wmoid': wmo_id,
        'name': 'Unknown',
        'description': acars_descs.get(wmo_id, 'Unknown'),
        'lat': None,
        'lon': None,
        'distance': None
    }
    if os.path.exists(dat_path):
        try:
            with open(dat_path, 'r', encoding='utf-8', errors='ignore') as f:
                f.readline()
                f.readline()
                for line in f:
                    if len(line) >= 70:
                        w_id = line[0:11].strip()[-5:]
                        if w_id == wmo_id:
                            try:
                                lat = float(line[12:20].strip())
                                lon = float(line[21:30].strip())
                                name = line[41:71].strip()
                                station_info['name'] = name
                                station_info['lat'] = lat
                                station_info['lon'] = lon
                                if wmo_id not in acars_descs:
                                    station_info['description'] = name
                                if lidar_coords:
                                    station_info['distance'] = haversine(lidar_coords[0], lidar_coords[1], lat, lon)
                                break
                            except ValueError:
                                pass
        except Exception:
            pass
    return station_info

def get_stations_sorted_by_distance(lat_target, lon_target, dat_file_path, max_distance_km=100.0):
    acars_descs = load_acars_descriptions()
    stations_list = []
    with open(dat_file_path, 'r', encoding='utf-8', errors='ignore') as f:
        f.readline()  # Skip "Downloaded from: ..." line
        f.readline()  # Skip header line
        for line in f:
            if len(line) < 70:
                continue
            
            wmo_id_full = line[0:11].strip()
            wmo_id = wmo_id_full[-5:]
            if not wmo_id.isdigit():
                continue
                
            try:
                lat = float(line[12:20].strip())
                lon = float(line[21:30].strip())
            except ValueError:
                continue
                
            name = line[41:71].strip()
            desc = acars_descs.get(wmo_id, name)
            
            distance = haversine(lat_target, lon_target, lat, lon)
            if max_distance_km is not None and distance > max_distance_km:
                continue
            stations_list.append({
                'wmoid': wmo_id,
                'name': name,
                'lat': lat,
                'lon': lon,
                'description': desc,
                'distance': distance
            })
    
    stations_list.sort(key=lambda x: x['distance'])
    return stations_list

def write_radiosonde_header(stat, curr_info, curr_dt, date_label, snd_header_lines, wy_name=''):
    script_dir = os.path.dirname(os.path.abspath(__file__))
    lpp_l1_dir = os.path.dirname(script_dir)
    header_file_path = os.path.join(lpp_l1_dir, "radiosonde_header.txt")
    try:
        st_name = curr_info.get('name') if curr_info.get('name') != 'Unknown' else (wy_name or stat)
        st_desc = curr_info.get('description') if curr_info.get('description') != 'Unknown' else (wy_name or stat)

        with open(header_file_path, 'w') as hf:
            hf.write("Downloaded from the Wyoming database, https://weather.uwyo.edu/upperair/sounding.shtml\n")
            hf.write(f"Date of the radiosonde: {curr_dt.strftime('%Y-%m-%d %H:%M:%S UTC')} ({date_label})\n")
            hf.write(f"Station code (wmoid): {curr_info.get('wmoid', stat)}\n")
            hf.write(f"Station name: {st_name}\n")
            hf.write(f"Station description: {st_desc}\n")
            if curr_info.get('lat') is not None and curr_info.get('lon') is not None:
                hf.write(f"Coordinates of the radiosonde station: Latitude {curr_info['lat']:.4f}, Longitude {curr_info['lon']:.4f}\n")
            else:
                hf.write("Coordinates of the radiosonde station: N/A\n")
            if curr_info.get('distance') is not None:
                hf.write(f"Distance to the lidar: {curr_info['distance']:.2f} km\n")
            else:
                hf.write("Distance to the lidar: N/A\n")
            for h_line in snd_header_lines:
                hf.write(f"{h_line}\n")
        print(f"Header saved: {header_file_path}")
    except Exception as e:
        print_warning(f"Warning: Could not save radiosonde header file: {e}")

def download_for_stations(stations, years, months, idates, edates, output_dir, station_info=None, lidar_coords=None):
    iurl = "https://weather.arcc.uwyo.edu/wsgi/sounding?"
    downloaded_files = []
    max_len = len(years)
    
    for stat in set(stations):
        curr_info = station_info if (station_info and station_info.get('wmoid') == stat) else get_station_info_by_id(stat, lidar_coords)
        for idx in range(max_len):
            try:
                start_day = int(idates[idx][:2])
                start_hour = int(idates[idx][2:])
                end_day = int(edates[idx][:2])
                end_hour = int(edates[idx][2:])
                
                start_dt = datetime(int(years[idx]), int(months[idx]), start_day, start_hour)
                end_dt = datetime(int(years[idx]), int(months[idx]), end_day, end_hour)
            except Exception as e:
                print_error(f"Error parsing dates for station {stat}: {e}")
                continue

            print(f"Retrieving data for station {stat} from {start_dt} to {end_dt}...")
            
            target_dts = []
            from datetime import timedelta
            curr_day = start_dt.date()
            end_day_val = end_dt.date()
            while curr_day <= end_day_val:
                for hour in (0, 12):
                    chk_dt = datetime(curr_day.year, curr_day.month, curr_day.day, hour)
                    if start_dt <= chk_dt <= end_dt:
                        target_dts.append(chk_dt)
                curr_day += timedelta(days=1)
            target_dts = sorted(list(set(target_dts)))

            for curr_dt in target_dts:
                expected_filename = f"rad_{stat}_{curr_dt.strftime('%Y%m%d%H')}.csv"
                expected_output = os.path.join(output_dir, expected_filename)
                if os.path.isfile(expected_output) and os.path.getsize(expected_output) > 0:
                    print_success(f"  Already downloaded: '{expected_output}' (skipping download)")
                    print_success(f"Successfully wrote '{expected_output}' !!")
                    downloaded_files.append(expected_output)
                    write_radiosonde_header(
                        stat,
                        curr_info,
                        curr_dt,
                        curr_dt.strftime('%HZ %d %b %Y'),
                        ["Cached local radiosonde file used (skipping server download)."]
                    )
                    continue

                dt_str = curr_dt.strftime("%Y-%m-%d %H:00:00")
                dt_encoded = urllib.parse.quote(dt_str)
                url = f"{iurl}datetime={dt_encoded}&id={stat}&src=UNKNOWN&type=TEXT:LIST"
                
                print(f"  Checking {dt_str} ...")
                
                pagina = gets_html(url)
                if not pagina or "Unable to retrieve the data" in pagina:
                    continue
                    
                soup = BeautifulSoup(pagina, 'html.parser')
                ofilen = f"rad_{stat}_"
                
                headers = soup.find_all("h1")
                if not headers:
                    continue
                    
                pres = soup.find_all("pre")
                if not pres:
                    continue
                    
                try:
                    snd_h1 = headers[0].text.strip().split(' at ')
                    if len(snd_h1) > 1:
                        try:
                            snd_time = datetime.strptime(snd_h1[1].strip(), '%H UTC %d %b %Y').strftime("%Y%m%d%H")
                        except ValueError:
                            snd_time = datetime.strptime(snd_h1[1].strip(), '%HZ %d %b %Y').strftime("%Y%m%d%H")
                            
                        snd_filename = ofilen + snd_time + '.csv'
                        snd_output = os.path.join(output_dir, snd_filename)
                        
                        raw_text = pres[0].text.split('\n')
                        data_lines = [line for line in raw_text[4:] if line.strip()]
                        
                        if not data_lines:
                            print_warning(f"No data lines found in sounding for station {stat}.")
                            continue

                        col_counts = [len(line.strip().split()) for line in data_lines]
                        if not col_counts:
                            continue
                        
                        from collections import Counter
                        most_common_count = Counter(col_counts).most_common(1)[0][0]
                        
                        header = "HGHT[m],TEMP[K],PRES[Pa]"
                        csv_lines = [header]

                        for line in data_lines:
                            cols = line.strip().split()
                            if len(cols) == most_common_count:
                                try:
                                    p_pa = float(cols[0]) * 100
                                    hght = float(cols[1])
                                    t_k = float(cols[2]) + 273.15
                                    
                                    csv_lines.append(f"{hght:.1f},{t_k:.2f},{p_pa:.1f}")
                                except (ValueError, IndexError):
                                    pass
                            else:
                                pass

                        with open(snd_output, 'w') as of:
                            of.write('\n'.join(csv_lines))
                        
                        print_success(f"Successfully wrote '{snd_output}' !!")
                        downloaded_files.append(snd_output)

                        # Extract and save the header of the downloaded radiosonde
                        snd_header_lines = []
                        dashed_count = 0
                        for r_line in raw_text:
                            if r_line.strip().startswith('---'):
                                dashed_count += 1
                                snd_header_lines.append(r_line)
                                if dashed_count == 2:
                                    break
                            elif dashed_count > 0:
                                snd_header_lines.append(r_line)

                        if not snd_header_lines:
                            snd_header_lines = [l for l in raw_text[:5] if l.strip()]

                        wy_name = snd_h1[0].replace(stat, '').replace('Observations', '').replace('Observation', '').strip()
                        write_radiosonde_header(stat, curr_info, curr_dt, snd_h1[1].strip(), snd_header_lines, wy_name=wy_name)
                except Exception as e:
                    print_error(f"Error parsing sounding for station {stat} at {dt_str}: {e}")
    return downloaded_files

def save_us_standard_header(header_file_path=None):
    if header_file_path is None:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        lpp_l1_dir = os.path.dirname(script_dir)
        header_file_path = os.path.join(lpp_l1_dir, "radiosonde_header.txt")
    header_content = (
        "Model: US Standard Atmosphere 1976 (US-StdA_DB_m_K_Pa_60km.csv)\n"
        "Reference: U.S. Standard Atmosphere, 1976, NOAA/NASA/USAF (U.S. Government Printing Office, Washington, D.C.)\n"
        "Note: Fallback used because no radiosonde could be downloaded from the Wyoming database.\n"
        "-----------------------------------------------------------------------------\n"
        "   HGHT       TEMP       PRES\n"
        "      m          K         Pa\n"
        "-----------------------------------------------------------------------------\n"
    )
    try:
        with open(header_file_path, 'w') as hf:
            hf.write(header_content)
        print(f"Header saved (US Standard Atmosphere fallback): {header_file_path}")
    except Exception as e:
        print_warning(f"Warning: Could not save default US Standard Atmosphere header: {e}")

def main():
    parser = argparse.ArgumentParser(description="Retrieve sounding data from U. Wyoming data-base.")
    parser.add_argument("-y", "--year", help="year(s) to retrieve from, comma-separated", required=True)
    parser.add_argument("-m", "--month", help="month(s) to retrieve from, comma-separated", required=True)
    parser.add_argument("-i", "--InitialDate", help="Initial date(s) of the period to retrieve from [DD][HH], comma-separated", required=True)
    parser.add_argument("-e", "--EndDate", help="End date(s) of the period to retrieve from [DD][HH], comma-separated", required=True)
    parser.add_argument("-r", "--Region", help="region", required=False)
    parser.add_argument("-s", "--station", help="station number(s), comma-separated")
    parser.add_argument("-f", "--station-file", help="file containing stations to retrieve")
    parser.add_argument("-lat_long_lidar", nargs=2, type=float, metavar=('LAT', 'LON'), help="Latitude and longitude coordinates of the LIDAR station")
    parser.add_argument("-o", "--output", help="output folder for radiosoundings (default: ./radiosondes)", default="./radiosondes")
    
    args = parser.parse_args()

    # Validate conditional requirements
    if not args.lat_long_lidar:
        if not args.Region:
            parser.error("the following arguments are required when not using -lat_long_lidar: -r/--Region")
        if not args.station and not args.station_file:
            parser.error("either -s/--station or -f/--station-file is required when not using -lat_long_lidar")

    # Create output directory if it doesn't exist
    if not os.path.exists(args.output):
        print(f"Creating directory: {args.output}")
        os.makedirs(args.output)

    years = [y.strip() for y in args.year.split(',')]
    months = [str(int(m.strip())).zfill(2) for m in args.month.split(',')]
    idates = [d.strip() for d in args.InitialDate.split(',')]
    edates = [d.strip() for d in args.EndDate.split(',')]

    max_len = max(len(years), len(months), len(idates), len(edates))
    
    if any(len(lst) not in (1, max_len) for lst in [years, months, idates, edates]):
        print_error("Error: If multiple dates are provided, year, month, InitialDate, and EndDate must have the same number of elements (or exactly 1).")
        return

    if len(years) == 1: years *= max_len
    if len(months) == 1: months *= max_len
    if len(idates) == 1: idates *= max_len
    if len(edates) == 1: edates *= max_len

    stations = []
    if args.lat_long_lidar:
        lat_target, lon_target = args.lat_long_lidar
        dat_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'WMO_IDs.dat')
        if not os.path.exists(dat_path):
            dat_path = 'WMO_IDs.dat'
        
        if not os.path.exists(dat_path):
            print_error(f"Error: Database file not found: {dat_path}")
            return
            
        sorted_stations = get_stations_sorted_by_distance(lat_target, lon_target, dat_path, max_distance_km=100.0)
        downloaded_files = []
        if not sorted_stations:
            print_error("Error: Could not find any valid station within 100 km in database.")
        else:
            for i, station in enumerate(sorted_stations[:5]): # Try top 5 nearest stations within 100 km
                print(f"Nearest radiosounding station located: {station['name']} ({station['description']}) [WMO ID: {station['wmoid']}]")
                print(f"Distance to lidar station coordinates: {station['distance']:.2f} km")
                
                downloaded_files = download_for_stations([station['wmoid']], years, months, idates, edates, args.output, station_info=station, lidar_coords=args.lat_long_lidar)
                if downloaded_files:
                    break
                else:
                    print_error(f"Warning: Failed to download soundings from station {station['wmoid']}. Trying next nearest...")
    else:
        if args.station:
            stations.extend([s.strip() for s in args.station.split(',')])
        if args.station_file:
            with open(args.station_file, 'r') as sf:
                for line in sf:
                    line = line.strip()
                    if line and not line.startswith('#'):
                        parts = line.split('\t')
                        if len(parts) >= 3 and parts[2].isdigit() and parts[2] != '0':
                            stations.append(parts[2])
                        elif line.isdigit():
                            stations.append(line)

        if not stations:
            print_error("Error: No stations provided.")
            return

        downloaded_files = download_for_stations(stations, years, months, idates, edates, args.output, lidar_coords=args.lat_long_lidar)
            
    if not downloaded_files:
        print_error("\nNo sounding data found on the server for the requested period.")
        save_us_standard_header()

if __name__ == "__main__":
    main()
