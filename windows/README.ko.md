# 윈도우용 tt-umd

tt-umd는 프로그램과 Tenstorrent 카드의 드라이버 사이에 있는 라이브러리입니다. tt-metal, TT-NN, tt-exalens가 이 위에서 돕니다.

이 가지는 **tt-umd 0.9.20을 윈도우 11로 옮긴 것이고, [tt-wind](https://github.com/SoakLab/tt-wind) 드라이버와 함께 씁니다.**
tt-wind가 리눅스의 tt-kmd 자리를 맡습니다. 개인이 만드는 프로젝트이며 Tenstorrent가 만들거나 지원하지 않습니다.
[English](README.md)

**설치 꾸러미:** 파이썬 모듈은 [배포 페이지](https://github.com/SoakLab/tt-umd/releases)에 있어서 빌드하지 않아도 됩니다. 이 모듈을 쓰는
[tt-exalens](https://github.com/SoakLab/tt-exalens)의 윈도우용 포트는 따로 있습니다.

- [서로 맞는 버전](#서로-맞는-버전)
- [이 포크에서 바꾼 것](#이-포크에서-바꾼-것)
- [파이썬 모듈](#파이썬-모듈)
- [C++ 라이브러리 빌드](#c-라이브러리-빌드)
- [시험한 것](#시험한-것)
- [윈도우에서 안 되는 것](#윈도우에서-안-되는-것)
- [출처와 라이선스](#출처와-라이선스)

## 서로 맞는 버전

윈도우용 포트들이 서로 어떻게 이어지는지는 [무엇이 필요한가요](https://github.com/SoakLab/tt-wind/blob/p100-p150/docs/which.ko.md)에 있습니다.

| 부품 | 버전 |
|---|---|
| 드라이버 | [tt-wind](https://github.com/SoakLab/tt-wind) 100.4.11.0 |
| **tt-umd (이 가지)** | **0.9.20**, 설치 꾸러미(wheel)로는 0.9.20+windows1 |
| [tt-exalens](https://github.com/SoakLab/tt-exalens) | 0.4.6+windows1. 정확히 tt-umd 0.9.20을 요구합니다 |
| [tt-metal](https://github.com/SoakLab/tt-metal/tree/p150-windows/windows) | 자기 안에 따로 든 tt-umd를 쓰고 이 꾸러미는 쓰지 않습니다. tt-metal 0.86에 든 것이 이 가지이고, 0.81에 든 것은 0.9.13입니다 |

`+windows1`은 윈도우로 옮긴 판이라는 표시입니다. `tt-umd==0.9.20`이라는 조건은 이 판도 받아들입니다
([PEP 440](https://peps.python.org/pep-0440/#version-matching)).

## 이 포크에서 바꾼 것

| | 누구의 것 | 더해진 것 |
|---|---|---|
| 1 | [Tenstorrent](https://github.com/tenstorrent/tt-umd), 2026년 12월 18일 (0.9.20) | 리눅스용 tt-umd |
| 2 | [InputNamePlz](https://github.com/InputNamePlz/tt-umd), 2026년 12월 3일까지 커밋 16개 | 윈도우로 옮기는 일의 대부분 |
| 3 | **이 포크**, 2026년 12월 26일부터 | 아래에 적은 것 |

윈도우로 옮기며 바뀐 것 전부를 보려면 `git diff 4d4139a3 p100-p150`를 실행하세요.

| 커밋 | 하는 일 |
|---|---|
| `5538a2a7` | [카드에 무슨 일이 있는지 알려 주는 오류](#무슨-일인지-알려-주는-오류) |
| `217b8a02` | 리눅스처럼 [읽기와 쓰기를 다른 통로로](#읽기와-쓰기를-다른-통로로) |
| `49ed69f2` | 작업 관리자에 보일 [카드의 사용률과 메모리](#카드의-사용률과-메모리) |
| `27421e01`, `a9fb3a77` | 윈도우용 파이썬 모듈, 라이선스를 모두 담은 설치 꾸러미, 이 안내문 |
| `06b3d382`, `c5876abd` | tt-umd 0.9.20에 맞춤 |
| `97ce02c4` | 0.9.20 뒤인 12월 24일에 Tenstorrent가 고친 것([#4370](https://github.com/tenstorrent/tt-umd/pull/4370)): 프로그램이 기다리다 포기한 뒤에야 온 펌웨어의 답을 버립니다. 전에는 다음 메시지가 그것을 자기 답으로 알았습니다 |
| `80b8f6a5` | [카드가 프로그램의 메모리를 직접](#카드가-프로그램의-메모리를-직접) 읽고 씁니다 |
| `a88c040f` | [답을 멈춘 카드](#답을-멈춘-카드)를 드라이버에 알립니다 |

가지 `p100-p150-v2`에는 앞의 세 가지가 tt-umd 0.9.13 위에 있습니다. 이 포트의 tt-metal 0.81이 그것을 씁니다. tt-metal 0.86은 가지 `p100-p150`을 씁니다.

### 무슨 일인지 알려 주는 오류

전에는 아래의 상태가 모두 "입출력 오류" 하나였습니다. 그래서 프로그램은 카드가 사라진 것인지 아직 켜지는 중인지 구별할 수
없었습니다. 이제 상태마다 리눅스의 tt-kmd와 같은 오류 번호를 줍니다. 리눅스용으로 쓴 프로그램도 알맞게 행동합니다.

| 상태 | 오류 |
|---|---|
| 카드가 빠졌거나, 다시 시작됐거나, PC가 잠든 동안 전원을 잃음 | `ENODEV`: 다시 열어야 함 |
| 카드가 멈췄거나 다시 시작하는 중 | `ENODEV`: 다시 시작이 끝난 뒤 다시 열어야 함 |
| 펌웨어가 아직 켜지는 중(전원을 켠 뒤 최대 1분) | `EAGAIN`: 다시 시도 |
| 펌웨어가 제시간에 답하지 않음 | `ETIMEDOUT` |

### 읽기와 쓰기를 다른 통로로

프로그램은 "창"을 통해 카드에 닿습니다. 창은 PC 주소의 한 부분이고, 칩의 한 곳으로 이어집니다. *고정 통로*를 쓰면 한 창의
모든 읽기와 쓰기가 칩 안의 통신망에서 같은 길로 가고 순서가 지켜집니다. 읽기와 쓰기가 같은 고정 통로를 쓰면 PC가 멈출 수
있습니다(tt-umd 이슈 2735). 리눅스에서는 tt-umd가 둘을 다른 통로로 보냅니다.

윈도우 포트는 "고정 통로를 쓴다"고만 알리고 어느 것인지는 알리지 않아서, 둘이 같은 통로를 썼습니다. 이제
`tt_windows_configure_tlb()`가 창의 용도(읽기, 쓰기, 둘 다)도 알리고, 드라이버가 그에 맞는 통로를 고릅니다. 용도를 모르는 옛
드라이버에서는 고정 통로를 끄고, 카드가 접근마다 통로를 고르게 합니다.

### 카드의 사용률과 메모리

카드의 메모리를 나눠 주고 코어를 시작하는 일은 드라이버를 거치지 않으므로, 얼마나 쓰는지는 프로그램만 압니다.
`tt_windows_report_use()`는 쓰고 있는 메모리(바이트)와 코어가 일한 시간의 비율(1000분의 몇)을 tt-wind에 알립니다. 작업 관리자와
`ttwind-info`가 이것을 보여 줍니다. 1초에 한 번쯤 부르면 됩니다. 드라이버는 사용률을 3초 뒤에, 나머지는 프로그램이 카드를 닫을
때 잊습니다. 그래서 갑자기 끝난 프로그램의 값이 남지 않습니다. 100.4.7.0보다 앞선 드라이버에서는 오류를 돌려주고 아무 일도
하지 않습니다.

### 카드가 프로그램의 메모리를 직접

보통은 프로그램이 데이터를 드라이버의 버퍼에 복사하고, 카드가 거기서 가져갑니다. `SystemMemoryAllocator::map_user_buffer()`와
`allocate_buffer()`를 쓰면 카드가 프로그램의 메모리를 바로 읽고 씁니다. IOMMU(장치가 닿을 수 있는 메모리를 정해 주는 부품)를
켠 리눅스와 같습니다. 복사가 없어지므로 프로세서의 일이 줄고, PCIe가 복사보다 빠른 PC에서는 전송도 빨라질 수 있습니다.
빌려주는 일 자체가 여기서는 1GB에 0.5초쯤 걸렸으므로, 같은 메모리로 여러 번 전송할 때 씁니다. 다음이 모두 필요합니다.

- tt-wind 100.4.11.0 이상. 드라이버의 INF가 카드를 IOMMU 뒤에 두도록("DMA 다시 매핑") 윈도우에 부탁합니다.
- 윈도우 11 24H2 이상.
- BIOS에서 켜진 IOMMU(AMD는 "IOMMU"나 "AMD-Vi", 인텔은 "VT-d").

하나라도 없으면 `is_user_buffer_mapping_supported()`가 "안 됨"을 돌려주고, tt-metal 같은 프로그램은 전처럼 복사합니다. IOMMU는
주소를 맞추는 데만 쓰이는 것이 아닙니다. 빌려준 기간이 끝난 메모리에 카드가 닿지 못하게 막습니다. 전송 도중에 프로그램이 갑자기
끝나면, 카드는 아직 쓰고 있는데 윈도우는 그 메모리를 다른 프로그램에 주기 때문입니다.

리눅스와 다른 점: `bind_to_noc`로 빌려준 메모리의 주소는 그것을 쓰지 않을 때와 같고, 1GiB 버퍼의 자리를 차지하지 않습니다. PC 쪽
메모리 통로의 수는 늘 하나입니다.

### 답을 멈춘 카드

멈춘 카드를 한 번 더 읽을 때마다 PC 전체가 멈출 수 있습니다. 이제 tt-umd의 확인 기능이 멈춘 카드를 찾으면
`tt_windows_report_hang()`이 tt-wind(100.4.11.0 이상)에 알립니다. 드라이버는 카드를 다시 시작하거나 PC 전원을 껐다 켤 때까지 모든
프로그램에서 카드를 거둬들입니다. 프로그램은 오류를 받거나 끝나고, PC는 계속 돕니다.

이 방법들은 다른 드라이버와 운영체제에서도 누구나 쓰고, 바꾸고, 더 낫게 만들 수 있습니다. 창의 용도를 첫 접근에서 알아내거나
창 여러 개에 한꺼번에 정할 수도 있고, 사용률을 코어마다, 통로마다, 프로그램마다 알릴 수도 있습니다.

## 파이썬 모듈

파이썬 3.13(64비트)용이고 다른 버전에서는 불러올 수 없습니다(PC에 있는 버전은 `py -0p`로 봅니다). [릴리스](../../../releases)에서 받거나 Visual Studio 2022 Build Tools로 직접 만듭니다.

```bat
git clone -b p100-p150 https://github.com/SoakLab/tt-umd.git
cd tt-umd
windows\build-python.cmd "C:\Program Files\Python313\python.exe"
"C:\Program Files\Python313\python.exe" windows\make_wheel.py wheels
pip install wheels\tt_umd-0.9.20+windows1-cp313-cp313-win_amd64.whl
```

그냥 `pip install tt-umd`라고 하면 PyPI에서 찾는데, 거기에는 리눅스용만 있습니다.

두 프로그램이 카드 한 장을 동시에 쓰지 못하게 막는 잠금이 이 모듈에 들어 있습니다. tt-metal과 TT-NN은 카드를 여는 동안 이
잠금을 잡고 있습니다. 카드를 직접 다루는 프로그램을 만든다면 똑같이 잡아 주세요.

```python
import tt_umd

with tt_umd.RobustMutex("CHIP_IN_USE_0_PCIe"):   # 0번 카드가 빌 때까지 기다림
    ...
```

## C++ 라이브러리 빌드

Visual Studio 2022 Build Tools(C++ 항목)가 필요합니다. "x64 Native Tools" 명령 창에서 실행합니다.

```powershell
cmake -S . -B .build/windows-msvc -G Ninja -C windows/cmake/msvc-cache.cmake -DTT_UMD_BUILD_TESTS=ON
cmake --build .build/windows-msvc
.build\windows-msvc\test\umd\misc\umd_misc_tests.exe
.build\windows-msvc\test\umd\baremetal\baremetal_tests.exe
```

다른 CMake 프로젝트 안에 넣는 방법과 윈도우용 파일 하나하나가 하는 일은 [영어 안내](README.md#how-it-is-wired)에 있습니다.

## 시험한 것

PC 한 대, p150a 한 장(펌웨어 19.18, 코어 120개, tt-wind 100.4.11.0, 윈도우 11 26H2, PCIe 4.0 x4, AMD IOMMU)에서 확인했습니다.

- tt-umd의 시험. 카드를 다시 시작하거나 전력 한계를 바꾸는 시험과, 리눅스에만 있는 것이 필요한 시험은 뺐습니다. 카드에서 346개,
  카드 없이 563개가 통과했고 실패는 없습니다. 121개는 이 카드에서는 스스로 건너뜁니다.
- 카드에 빌려준 메모리. 코어 8개가 초당 14GB로 읽고 쓰는 도중에 프로그램을 강제로 끝냈고, 도중에 메모리를 돌려받는 것도 40번
  했습니다. 윈도우는 계속 돌았고, 돌려받은 뒤에는 한 값도 바뀌지 않았고, 그 뒤 카드의 계산이 맞았습니다.
- tt-metal과 TT-NN을 이 위에서 돌려 모두 몇 시간 동안 계산했습니다.
- 파이썬 모듈: 잠금, 그리고 tt-exalens와 TT-LLK 시험이 쓰는 기능.

확인하지 못한 것: Wormhole, p300, 카드 여러 장, 인텔 IOMMU에서 메모리 빌려주기, PCIe 5.0 x16에서 얼마나 빨라지는지.

## 윈도우에서 안 되는 것

- 카드에 들어 있는 전송 장치(DMA 엔진)를 쓰는 전송(여기서는 카드의 코어가 데이터를 옮깁니다)과 dma-buf 내보내기
- 카드 없이 흉내 내는 시뮬레이터
- 여러 프로그램에게 "카드를 다시 시작한다"고 알리는 통로, UBB 서버의 재시작
- JTAG 라이브러리 불러오기는 시험하지 않았습니다.
- 카드 읽기나 쓰기가 실패했을 때 프로그램이 스스로 되살아나는 기능(리눅스의 SIGBUS 처리)은 없습니다.

## 묻거나 알리기

이 저장소의 [이슈](https://github.com/SoakLab/tt-umd/issues)에 한국어나 영어로 남겨 주세요. Tenstorrent는 이 윈도우판을 지원하지 않습니다. 실행한 명령, 오류 글 전체,
윈도우와 드라이버와 꾸러미의 버전을 함께 적어 주시면 도움이 됩니다.

## 출처와 라이선스

tt-umd는 Tenstorrent의 것입니다. 윈도우로 옮기는 일의 대부분은 [InputNamePlz](https://github.com/InputNamePlz/tt-umd)가
했습니다. 이 포크는 카드가 없거나 쉬고 있을 때의 오류 번호, 읽기·쓰기 방향과 사용량을 tt-wind에 알리는 기능, 파이썬 모듈 빌드,
그리고 이 안내문을 더했습니다. 모두 [Apache License 2.0](../LICENSE)입니다.
[LICENSE_understanding.txt](../LICENSE_understanding.txt)도 함께 보세요.

설치 꾸러미(wheel)에는 아래 라이브러리가 고치지 않은 그대로 들어 있고, 그 라이선스 원문이 `dist-info/licenses` 폴더에 있습니다:
fmt(MIT), spdlog(MIT), tt-logger(Apache 2.0), yaml-cpp(MIT), nanobind(BSD 3-Clause), robin-map(MIT).
