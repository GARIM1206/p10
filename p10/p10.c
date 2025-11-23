#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 매크로 정의
#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200

// 전역 변수: 정렬 시 비교 횟수 누적용
long long sort_comparisons = 0;

// 학생 구조체 정의
typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    long long gradeProduct; // 1. 세 가지 성적의 곱을 저장할 변수
} Student;

/**
 * @brief CSV 파일에서 학생 데이터를 로드합니다.
 * @param filename 로드할 CSV 파일 이름
 * @param out_count 로드된 학생 수를 저장할 포인터
 * @return 로드된 Student 배열 포인터
 */
Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        perror("Failed to open file");
        return NULL;
    }

    char line[MAX_LINE_LEN];
    int capacity = 10;
    int count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);

    if (!arr) {
        perror("Memory allocation failed");
        fclose(fp);
        return NULL;
    }

    // 첫 줄(헤더) 건너뛰기
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        free(arr);
        *out_count = 0;
        return NULL;
    }

    while (fgets(line, sizeof(line), fp)) {
        // 메모리 부족하면 늘리기
        if (count >= capacity) {
            capacity *= 2;
            Student* temp = (Student*)realloc(arr, sizeof(Student) * capacity);
            if (!temp) {
                perror("Reallocation failed");
                free(arr);
                fclose(fp);
                return NULL;
            }
            arr = temp;
        }

        Student s;
        char* token;

        // ID
        token = strtok(line, ",");
        if (token) s.id = atoi(token); else continue;

        // 이름
        token = strtok(NULL, ",");
        if (token) strncpy(s.name, token, MAX_NAME_LEN - 1); else continue;
        s.name[MAX_NAME_LEN - 1] = '\0';

        // 성별
        token = strtok(NULL, ",");
        if (token) s.gender = token[0]; else continue;

        // 국어
        token = strtok(NULL, ",");
        if (token) s.korean = atoi(token); else continue;

        // 영어
        token = strtok(NULL, ",");
        if (token) s.english = atoi(token); else continue;

        // 수학
        token = strtok(NULL, ",");
        if (token) s.math = atoi(token); else continue;

        // 세 가지 성적의 곱 계산 및 저장
        s.gradeProduct = (long long)s.korean * s.english * s.math;

        arr[count++] = s;
    }

    fclose(fp);

    // 사용된 메모리 크기에 맞게 최종적으로 조정
    Student* tight = realloc(arr, sizeof(Student) * count);

    if (!tight) {
        fprintf(stderr, "Warning: Tight reallocation failed, using original memory.\n");
        *out_count = count;
        return arr;
    }
    *out_count = count;
    return tight;
}

/**
 * @brief 병합 정렬의 병합 단계. gradeProduct를 기준으로 정렬합니다.
 */
void merge(Student arr[], int left, int mid, int right) {
    int i, j, k;
    int n1 = mid - left + 1;
    int n2 = right - mid;

    Student* L = (Student*)malloc(sizeof(Student) * n1);
    Student* R = (Student*)malloc(sizeof(Student) * n2);

    for (i = 0; i < n1; i++) L[i] = arr[left + i];
    for (j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    i = 0; j = 0; k = left;
    while (i < n1 && j < n2) {
        sort_comparisons++; // 정렬 비교 횟수 증가
        if (L[i].gradeProduct <= R[j].gradeProduct) {
            arr[k] = L[i];
            i++;
        }
        else {
            arr[k] = R[j];
            j++;
        }
        k++;
    }

    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
}

/**
 * @brief 병합 정렬 함수. gradeProduct를 기준으로 정렬합니다.
 */
void mergeSort(Student arr[], int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        mergeSort(arr, left, mid);
        mergeSort(arr, mid + 1, right);
        merge(arr, left, mid, right);
    }
}

/**
 * @brief 이진 탐색 함수. gradeProduct를 기준으로 탐색합니다.
 * @param comparisons 탐색 비교 횟수를 저장할 포인터
 * @return 타겟이 발견된 인덱스, 없으면 -1
 */
int binarySearch(Student arr[], int n, long long target, long long* comparisons) {
    int left = 0, right = n - 1;
    *comparisons = 0;

    while (left <= right) {
        int mid = left + (right - left) / 2;

        (*comparisons)++; // 첫 번째 비교 (==)
        if (arr[mid].gradeProduct == target) return mid;

        (*comparisons)++; // 두 번째 비교 (<)
        if (arr[mid].gradeProduct < target) left = mid + 1;
        else right = mid - 1;
    }
    return -1;
}

int main() {
    int count = 0;
    int i;

    // 데이터 로드
    Student* students = load_students("dataset_id_ascending.csv", &count);

    if (students == NULL) {
        printf("파일을 찾거나 로드하는 데 실패했습니다. 프로그램을 종료합니다.\n");
        return 1;
    }
    printf(">> 데이터 로드 성공: %d명\n", count);

    // 2. 0 ~ 1,000,000 사이 임의의 값 생성
    srand((unsigned int)time(NULL));
    // rand() * rand()를 사용하여 100만 이상의 큰 범위의 임의 값 생성
    long long target = ((long long)rand() * rand()) % 1000001;

    printf("\n[탐색 목표 임의의 값 (성적 곱): %lld]\n\n", target);

    // 순차 탐색
    long long seq_comparisons = 0;
    int found_idx = -1;

    for (i = 0; i < count; i++) {
        seq_comparisons++;
        if (students[i].gradeProduct == target) {
            found_idx = i;
            break;
        }
    }
    printf(">> 순차 탐색 비교 횟수: %lld회 (탐색 결과: %s)\n", seq_comparisons, (found_idx != -1 ? "성공" : "실패"));

    // 3. 정렬 + 이진 탐색
    sort_comparisons = 0;
    // gradeProduct 기준으로 병합 정렬 수행
    clock_t start = clock();
    mergeSort(students, 0, count - 1);
    clock_t end = clock();
    double sort_time = (double)(end - start) / CLOCKS_PER_SEC;

    long long bin_comparisons = 0;
    int bin_idx = binarySearch(students, count, target, &bin_comparisons);

    printf(">> 정렬 시간 (참고): %.4f 초\n", sort_time);
    printf(">> 정렬 + 이진탐색 총 비교 횟수: %lld회 (정렬 %lld회 + 탐색 %lld회)",
        sort_comparisons + bin_comparisons, sort_comparisons, bin_comparisons);
    printf(" (탐색 결과: %s)\n", (bin_idx != -1 ? "성공" : "실패"));

    free(students);
    return 0;
}