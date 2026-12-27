# 윈도우용 tt-umd

tt-umd는 프로그램과 Tenstorrent 카드의 드라이버 사이에 있는 라이브러리입니다. tt-metal, TT-NN, tt-exalens가 이 위에서 돕니다.

이 가지는 **tt-umd 0.9.17을 윈도우 11로 옮긴 것이고, [tt-wind](https://github.com/luxlith/tt-wind) 드라이버와 함께 씁니다.**
tt-wind가 리눅스의 tt-kmd 자리를 맡습니다. 개인이 만드는 프로젝트이며 Tenstorrent가 만들거나 지원하지 않습니다.
[English](README.md)

- [서로 맞는 버전](#서로-맞는-버전)
- [파이썬 모듈](#파이썬-모듈)
- [C++ 라이브러리 빌드](#c-라이브러리-빌드)
- [시험한 것](#시험한-것)
- [윈도우에서 안 되는 것](#윈도우에서-안-되는-것)
- [출처와 라이선스](#출처와-라이선스)

## 서로 맞는 버전

| 부품 | 버전 |
|---|---|
| 드라이버 | [tt-wind](https://github.com/luxlith/tt-wind) 100.4.8.0 |
| **tt-umd (이 가지)** | **0.9.17**, 설치 꾸러미(wheel)로는 0.9.17+windows1 |
| [tt-exalens](https://github.com/luxlith/tt-exalens) | 0.4.4+windows1. 정확히 tt-umd 0.9.17을 요구합니다 |
| [tt-metal](https://github.com/luxlith/tt-metal/tree/p150-windows/windows) | 자기 안에 따로 든 tt-umd(원본 tt-metal이 정한 0.9.13)를 쓰고, 이것은 쓰지 않습니다 |

`+windows1`은 윈도우로 옮긴 판이라는 표시입니다. `tt-umd==0.9.17`이라는 조건은 이 판도 받아들입니다
([PEP 440](https://peps.python.org/pep-0440/#version-matching)).

## 파이썬 모듈

파이썬 3.13(64비트)용이고 다른 버전에서는 불러올 수 없습니다(PC에 있는 버전은 `py -0p`로 봅니다). [릴리스](../../../releases)에서 받거나 Visual Studio 2022 Build Tools로 직접 만듭니다.

```bat
git clone -b p100-p150 https://github.com/luxlith/tt-umd.git
cd tt-umd
windows\build-python.cmd "C:\Program Files\Python313\python.exe"
"C:\Program Files\Python313\python.exe" windows\make_wheel.py wheels
pip install wheels\tt_umd-0.9.17+windows1-cp313-cp313-win_amd64.whl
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

PC 한 대, p150a 한 장(펌웨어 19.18, 코어 120개, tt-wind 100.4.8.0)에서 확인했습니다.

- tt-umd의 시험. 카드를 다시 시작하거나 전력 한계를 바꾸는 시험은 뺐습니다. 카드에서 262개, 카드 없이 437개가 통과했고 실패는
  없습니다. 44개는 이 카드에서는 스스로 건너뜁니다.
- tt-metal과 TT-NN을 이 위에서 돌려 모두 몇 시간 동안 계산했습니다.
- 파이썬 모듈: 잠금, 그리고 tt-exalens와 TT-LLK 시험이 쓰는 기능.

확인하지 못한 것: Wormhole, p300, 카드 여러 장.

## 윈도우에서 안 되는 것

- 카드가 PC 메모리를 직접 읽고 쓰는 기능(DMA 버퍼, IOMMU, dma-buf 내보내기)
- 카드 없이 흉내 내는 시뮬레이터
- 여러 프로그램에게 "카드를 다시 시작한다"고 알리는 통로, UBB 서버의 재시작
- JTAG 라이브러리 불러오기는 시험하지 않았습니다.
- 카드 읽기나 쓰기가 실패했을 때 프로그램이 스스로 되살아나는 기능(리눅스의 SIGBUS 처리)은 없습니다.

## 출처와 라이선스

tt-umd는 Tenstorrent의 것입니다. 윈도우로 옮기는 일의 대부분은 [InputNamePlz](https://github.com/InputNamePlz/tt-umd)가
했습니다. 이 포크는 카드가 없거나 쉬고 있을 때의 오류 번호, 읽기·쓰기 방향과 사용량을 tt-wind에 알리는 기능, 파이썬 모듈 빌드,
그리고 이 안내문을 더했습니다. 모두 [Apache License 2.0](../LICENSE)입니다.
[LICENSE_understanding.txt](../LICENSE_understanding.txt)도 함께 보세요.

설치 꾸러미(wheel)에는 아래 라이브러리가 고치지 않은 그대로 들어 있고, 그 라이선스 원문이 `dist-info/licenses` 폴더에 있습니다:
fmt(MIT), spdlog(MIT), tt-logger(Apache 2.0), yaml-cpp(MIT), nanobind(BSD 3-Clause), robin-map(MIT).
