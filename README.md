# N-Queen 알고리즘 비교 실험

고급알고리즘 개인프로젝트입니다. N-Queen 문제를 표준 백트래킹, 비트마스크 백트래킹, 최소 충돌(Min-Conflicts) 세 가지 방법으로 풀고, 실행 시간·상태 전이 횟수·메모리 사용량을 비교했습니다.

## 비교한 알고리즘

세 알고리즘 모두 C++20으로 작성했고, 스레드 하나로만 실행합니다.

- **StandardBacktracking**: 한 행씩 내려가며 깊이 우선 탐색을 합니다. 퀸을 놓을 때마다 앞에서 놓은 행들과 하나씩 비교해서(선형 검사) 충돌을 확인합니다.
- **BitmaskBacktracking**: 깊이 우선 탐색을 하되, 열과 두 대각선의 사용 여부를 비트마스크로 관리합니다. N이 64보다 크면 풀지 않고 `UNSUPPORTED`로 기록합니다.
- **MinConflicts**: 무작위 배치에서 시작하는 지역 탐색입니다. 이동 시도가 `4 * N`번을 넘으면 처음부터 다시 시작(재시작)합니다. 해를 하나만 찾고, 모든 해를 세지는 않습니다.

실험은 서로 다른 두 트랙으로 나뉩니다.

| 트랙 | 목표 | 알고리즘 | 보드 크기(N) |
|---|---|---|---|
| A | 모든 해 찾기 | StandardBacktracking, BitmaskBacktracking | 8, 10, 12, 14, 15, 16 |
| B | 해 하나 찾기 | StandardBacktracking, BitmaskBacktracking, MinConflicts | 8, 12, 16, 20, 24, 28, 32, 50, 100, 500, 1000 |

## 폴더 구조

```text
Makefile
README.md
src/
  main.cpp          실험 진행, 측정, CSV 저장
  nqueen.cpp        세 알고리즘 구현
  nqueen.hpp
scripts/
  plot_results.py   CSV를 읽어 그래프 그리기
build/
  nqueen            컴파일된 실행 파일
results/
  track_a_all.csv
  track_b_single.csv
  track_a_time.png
  track_b_time.png
  track_b_transitions.png
  benchmark_log.txt
  verify_log.txt
  environment.txt
```

`results/` 폴더는 실험을 실행하면 자동으로 만들어지고, 만들어진 CSV 파일과 그래프가 여기에 저장됩니다.

## 실행 방법

처음 보는 사람도 위에서부터 순서대로 따라 하면 실험을 다시 돌려 볼 수 있습니다.

### 1. 필요한 것

- `g++` 10 이상 (C++20 지원)
- GNU Make
- Python 3
- pandas, matplotlib (Python 패키지)

**Windows를 쓰는 경우:** 이 코드는 메모리 측정에 `getrusage`(`<sys/resource.h>`)를 쓰는데, Windows에는 이 기능이 없어서 그대로는 컴파일되지 않습니다. 아래 둘 중 하나를 사용하세요.

- **GitHub Codespaces (가장 간단함)**: 이 저장소 GitHub 페이지에서 **Code → Codespaces → Create codespace**를 누릅니다. 브라우저에 리눅스 개발 환경이 열리고, g++·Make·Python 3가 이미 깔려 있습니다. 저장소도 이미 받아져 있으니 2단계는 건너뛰고, 열린 터미널에서 3단계부터 하면 됩니다.
- **WSL (Ubuntu)**: WSL의 Ubuntu 터미널을 열고, 먼저 필요한 도구를 설치합니다.

  ```sh
  sudo apt update
  sudo apt install -y build-essential git python3 python3-pip python3-venv
  ```

### 2. 저장소 받기

```sh
git clone https://github.com/jiwon5042/algori_proj.git
cd algori_proj
```

### 3. Python 패키지 설치

```sh
python3 -m pip install pandas matplotlib
```

Ubuntu 24.04(WSL 포함)에서 `externally-managed-environment` 오류가 나오면, 가상 환경을 만든 뒤 그 안에서 설치하세요.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install pandas matplotlib
```

### 4. 정확성 확인

```sh
make verify
```

`-std=c++20 -O3 -Wall -Wextra` 옵션으로 컴파일한 뒤 다음을 확인합니다.

- N=8, N=12에서 모든 해의 개수가 알려진 값(92개, 14,200개)과 같은지
- 해 하나 찾기 결과가 올바른 배치인지 (백트래킹 두 방식은 N=8, MinConflicts는 N=1과 N=1000)
- 비트마스크 방식이 N=65를 `UNSUPPORTED`로 처리하는지

모두 통과하면 마지막 줄에 `Verification succeeded.`가 나옵니다.

참고: 저장소에 이미 컴파일된 `build/nqueen`이 들어 있어서, `make`가 컴파일을 건너뛸 수 있습니다. 직접 새로 컴파일하고 싶으면 `make clean`을 먼저 실행하세요.

### 5. 실험 실행

```sh
make benchmark
```

- 실행 파일을 빌드하고 `results/` 폴더를 만든 뒤, 트랙 A와 B를 모두 실행합니다(`--all`).
- 다 끝나는 데 **15~20분 정도** 걸립니다.
- **`results/`에 있던 기존 CSV 파일(`track_a_all.csv`, `track_b_single.csv`)을 덮어씁니다.** 제출한 결과를 보존하려면 미리 복사해 두세요.

트랙 하나만 따로 돌릴 수도 있습니다.

```sh
./build/nqueen --track-a
./build/nqueen --track-b
```

### 6. 그래프 그리기

```sh
python3 scripts/plot_results.py
```

두 CSV 파일을 읽어서 300 DPI 그래프 3장(`track_a_time.png`, `track_b_time.png`, `track_b_transitions.png`)을 `results/`에 저장합니다(기존 그림은 덮어씀). 실행 시간 그래프에는 시간 초과(timeout)된 지점이 따로 표시됩니다.

## 입력 데이터

별도의 입력 파일은 없습니다. 실험에 쓰는 N 값은 모두 `src/main.cpp` 안에 정해져 있습니다.

- 트랙 A (`runTrackA`): N = 8, 10, 12, 14, 15, 16
- 트랙 B (`runTrackB`): N = 8, 12, 16, 20, 24, 28, 32, 50, 100, 500, 1000

MinConflicts의 무작위 시작 배치도 `src/main.cpp`에서 N과 반복 번호로 정한 고정 시드(`0x4e515545454e + N * 1009 + 반복 번호`)로 만들기 때문에, 다시 실행해도 같은 배치에서 시작합니다.

## 측정 규칙

- 알고리즘과 N의 조합마다 최대 50번 반복하고, 한 번 실행할 때 제한 시간은 10,000 ms입니다.
- 백트래킹은 노드를 65,536개 방문할 때마다, MinConflicts는 탐색을 한 번 돌 때마다 제한 시간을 확인합니다.
- 시간 초과가 나면 그 조합의 반복을 멈추고 `TIMEOUT`으로 기록한 뒤, 그 알고리즘의 다음 N으로 넘어갑니다.
- 비트마스크 방식이 지원하지 않는 크기는 `UNSUPPORTED`로 기록합니다.
- 성공한 실행 시간을 정렬한 뒤, 성공한 측정이 3번 이상이면 가장 짧은 값과 가장 긴 값을 빼고 평균을 내서 `trimmed_mean_ms`로 씁니다.
- `std_ms`는 성공한 실행들의 표본 표준편차이고, `avg_transitions`는 성공한 실행들의 상태 전이 횟수 평균입니다.
- 시간 초과된 실행은 위 통계에 넣지 않습니다. 대신 `attempts`와 `completed_runs`로 몇 번 시도해서 몇 번 성공했는지 보여 줍니다.
- 실행 중에는 반복마다 진행 상황을 출력하고, 마지막에 체크섬이 포함된 요약표를 출력합니다. 체크섬은 컴파일러 최적화 때문에 계산이 생략되는 것을 막기 위한 값입니다.

## CSV 열 설명

- `track`, `algorithm`, `n`, `status`: 어떤 측정인지(트랙, 알고리즘, N)와 결과 상태(`COMPLETED`, `TIMEOUT`, `UNSUPPORTED`).
- `attempts`, `completed_runs`: 시도한 반복 횟수와 성공한 반복 횟수.
- `trimmed_mean_ms`, `std_ms`, `avg_transitions`: 시간과 탐색 통계(위 측정 규칙 참고).
- `aux_bytes`: 탐색 상태를 저장하는 데 필요한 메모리를 이론적으로 계산한 값(바이트). 실행 환경이나 메모리 할당기가 따로 쓰는 메모리는 포함하지 않습니다.
- `peak_rss_kb`: `getrusage(RUSAGE_SELF)`로 얻은 프로세스의 최대 상주 메모리(peak RSS). 프로세스 전체에서 가장 높았던 값이므로, 실행 한 번이 쓴 메모리를 따로 잰 값은 아닙니다.
- `timeout_ms`: 시간 초과가 난 경우, 그 실행이 실제로 걸린 시간.
- `solutions`, `checksum`: 마지막 시도에서 찾은 해의 개수, 그리고 결과를 누적해서 만든 체크섬.

## 결과 파일 (`results/`)

- `track_a_all.csv`: 트랙 A(모든 해 찾기) 측정 결과.
- `track_b_single.csv`: 트랙 B(해 하나 찾기) 측정 결과.
- `track_a_time.png`: 트랙 A의 N별 실행 시간 그래프.
- `track_b_time.png`: 트랙 B의 N별 실행 시간 그래프.
- `track_b_transitions.png`: 트랙 B의 N별 평균 상태 전이 횟수 그래프.
- `benchmark_log.txt`: `make benchmark`를 실행했을 때 화면에 나온 내용(반복별 진행 상황과 마지막 요약표)을 저장한 기록.
- `verify_log.txt`: `make verify`를 실행했을 때 화면에 나온 검사 결과(PASS/FAIL)를 저장한 기록.
- `environment.txt`: 실험한 컴퓨터의 운영체제, CPU, 메모리, g++ 버전을 명령어로 확인해 저장한 기록.

## 실험 환경

| 항목 | 값 |
|---|---|
| 운영체제 | Ubuntu 24.04.5 LTS (GitHub Codespaces) |
| CPU | AMD EPYC 7763 64-Core Processor |
| 사용 가능한 코어 수 (`nproc`) | 2 |
| 메모리 | 7.8 GiB |
| 컴파일러 (`g++ --version`) | g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0 |
| 컴파일 옵션 | `-std=c++20 -O3 -Wall -Wextra` |
| GNU Make | 4.3 |
| Python | 3.14.2 |
| pandas | 3.1.1 |
| matplotlib | 3.11.2 |
| 실험 명령 | `make benchmark` |

운영체제·CPU·메모리·컴파일러는 `results/environment.txt`의 기록이고, 코어 수와 Make·Python·pandas·matplotlib 버전은 같은 Codespace에서 `nproc`, `make --version`, `python3 --version`, `python3 -c "import pandas, matplotlib; print(pandas.__version__, matplotlib.__version__)"`로 확인했습니다.

## 직접 작성한 부분과 라이브러리

외부 라이브러리는 쓰지 않았습니다. 코드에서 쓴 것은 다음과 같습니다.

- **C++ 표준 라이브러리**
  - `std::mt19937_64`, `std::uniform_int_distribution`: MinConflicts의 난수 생성
  - `std::shuffle`: MinConflicts의 무작위 시작 배치
  - `std::chrono` (`steady_clock`): 실행 시간 측정과 제한 시간 확인
  - `std::countr_zero`: 비트마스크에서 퀸을 놓은 열 번호 구하기
  - `std::filesystem::create_directories`: `results/` 폴더 만들기
  - 그 밖에 `std::vector`, `std::sort` 같은 기본 컨테이너와 알고리즘
- **POSIX `getrusage`**: 프로세스의 최대 메모리(`peak_rss_kb`) 측정
- **pandas, matplotlib**: `scripts/plot_results.py`에서 CSV를 읽고 그래프를 그리는 데 사용

코드(`src/`, `scripts/`, `Makefile`)는 GitHub Copilot에 실험 계획을 주고 작성을 요청해서 받았습니다. 이외 ai 사용 기록은 보고서 마지막 부분에 넣어두었습니다.
