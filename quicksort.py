def quicksort(arr):
    if len(arr) <= 1:
        return arr

    pivot = arr[len(arr) // 2]
    left = [x for x in arr if x < pivot]
    middle = [x for x in arr if x == pivot]
    right = [x for x in arr if x > pivot]

    return quicksort(left) + middle + quicksort(right)


def quicksort_inplace(arr, low=0, high=None):
    if high is None:
        high = len(arr) - 1

    if low < high:
        pivot_index = partition(arr, low, high)
        quicksort_inplace(arr, low, pivot_index - 1)
        quicksort_inplace(arr, pivot_index + 1, high)

    return arr


def partition(arr, low, high):
    pivot = arr[high]
    i = low - 1

    for j in range(low, high):
        if arr[j] <= pivot:
            i += 1
            arr[i], arr[j] = arr[j], arr[i]

    arr[i + 1], arr[high] = arr[high], arr[i + 1]
    return i + 1


if __name__ == "__main__":
    test_arr1 = [64, 34, 25, 12, 22, 11, 90]
    print("Original array:", test_arr1)
    sorted_arr1 = quicksort(test_arr1)
    print("Sorted array (functional):", sorted_arr1)

    test_arr2 = [64, 34, 25, 12, 22, 11, 90]
    print("\nOriginal array:", test_arr2)
    quicksort_inplace(test_arr2)
    print("Sorted array (in-place):", test_arr2)
