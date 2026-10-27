#ifndef MEDIANFILTER_H
#define MEDIANFILTER_H

class MedianFilter
{
private:
    static const int WINDOW_SIZE = 5;
    int buffer[WINDOW_SIZE];
    int sorted[WINDOW_SIZE];
    int index;
    bool filled;

    void insertion_sort(int arr[], int n);

public:
    MedianFilter();
    int filter(int new_value);
    void reset();
};

#endif