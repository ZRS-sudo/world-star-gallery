# World Star Gallery

한양대학교 ERICA 컴퓨터그래픽스 제6조 과제. OpenGL 3.3 Core 전시관으로, 해시계 방향광과 섀도 매핑, 평면 반사, Bloom, 전시 안내를 구현했다.

## 빌드

Windows에서 CMake 3.20 이상, C++17을 지원하는 Visual Studio C++ 도구, GLFW의 CMake 패키지, GLAD 0.1.x 생성 파일이 필요하다. GLAD는 OpenGL 3.3 Core, C/C++, 로더 포함으로 생성하고 `include`와 `src/glad.c`를 같은 디렉터리 아래에 둔다. GLFW는 설치 디렉터리 또는 CMake 설정 파일이 있는 경로를 지정한다.

```powershell
cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=C:/deps/glfw -DGLAD_ROOT=C:/deps/glad
cmake --build build --config Release
```

## 실행과 소재

이 저장소에는 프로젝트 소스와 출처표가 포함되어 있다. 수업에서 사용한 외부 모델, 텍스처 및 실행 바이너리는 포함하지 않았다. 수업 시연과 동일한 장면을 재현하려면 사용 권한을 갖춘 리소스와 해당 MTL·텍스처를 실행 파일 옆에 두어야 한다. OBJ의 상대 경로는 다음과 같다.

- `world_star_stage.obj`
- `Remielle_Final_pose.obj`
- `second_character/Second_Character.obj`
- `third_character/Wandi_Character.obj`
- `fourth_character/Sam_Character.obj`
- `fifth_character/Doro_Character.obj`

### 배포 모델 세 종의 다운로드 및 배치

| 전시 모델 | 원본 배포 페이지 | 실행 파일 기준 OBJ 경로 |
|---|---|---|
| Remielle Dan | [模之屋 배포 페이지](https://www.aplaybox.com/details/model/RnQfAOj9GWJ2) | `Remielle_Final_pose.obj` |
| 마이데이 (Mydei) | [模之屋 배포 페이지](https://www.aplaybox.com/details/model/pmdDTDTAvUsc) | `third_character/Wandi_Character.obj` |
| 샘 (S.A.M) | [模之屋 배포 페이지](https://www.aplaybox.com/details/model/JKDWgYjFzBhR) | `fourth_character/Sam_Character.obj` |

원본 배포 페이지에서 이용 조건을 확인한 뒤 모델을 내려받는다. 원본이 PMX 등 다른 형식이면 Blender 등에서 OBJ와 MTL로 내보내고, 표의 이름과 경로에 맞춰 배치한다. OBJ의 `mtllib` 항목은 실제 MTL 파일명과 일치해야 하며, MTL에 기록된 텍스처 상대 경로도 유지해야 한다. 수업 시연에서 사용한 포즈와 배치를 재현하려면 내보내기 전에 모델의 자세와 방향을 맞춘다.

세 링크는 해당 전시물의 원본 배포처이다. 수업 시연 장면 전체를 재현하려면 위 목록에 있는 나머지 전시물과 무대 리소스도 별도로 준비해야 한다.

F5는 해시계 모드, 6·9는 태양 고도, F9는 그림자, F4는 바닥 반사를 전환한다. 에셋 출처와 이용 조건은 [MODEL_CREDITS.txt](MODEL_CREDITS.txt)에 정리했다.
