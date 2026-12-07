import csv

with open('../logs/inf-0_bareer0.46m_logs_shifted.csv', 'r', newline='') as f_in, \
     open('../logs/inf-0_bareer0.46m_logs_shifted2.csv', 'w', newline='') as f_out:

    reader = csv.DictReader(f_in)
    writer = csv.DictWriter(f_out, fieldnames=reader.fieldnames)
    writer.writeheader()

    for row in reader:
        row['time_s'] = f"{float(row['time_s']) - 20:.3f}"
        writer.writerow(row)