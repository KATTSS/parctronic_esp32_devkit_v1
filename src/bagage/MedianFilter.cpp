#include "MedianFilter.h"

void MedianFilter::insertion_sort(int arr[], int n)
{
    for (int i = 1; i < n; i++)
    {
        int key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key)
        {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

MedianFilter::MedianFilter() : index(0), filled(false)
{
    for (int i = 0; i < WINDOW_SIZE; i++)
    {
        buffer[i] = 0;
        sorted[i] = 0;
    }
}

int MedianFilter::filter(int new_value)
{
    buffer[index] = new_value;
    index++;

    if (index >= WINDOW_SIZE)
    {
        index = 0;
        filled = true;
    }

    int active_size = filled ? WINDOW_SIZE : index;

    for (int i = 0; i < active_size; i++)
    {
        sorted[i] = buffer[i];
    }

    insertion_sort(sorted, active_size);

    return sorted[active_size / 2];
}

void MedianFilter::reset()
{
    index = 0;
    filled = false;
    for (int i = 0; i < WINDOW_SIZE; i++)
    {
        buffer[i] = 0;
        sorted[i] = 0;
    }
}