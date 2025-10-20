# Editor Screen Layout Definition

## Level 정의

편집기 화면은 3개의 레벨로 구성됩니다:

### Level 1: 상태창 (Status Bar)
- **위치**: 화면 제일 첫줄 (line 0)
- **기능**: 파일명, 커서 위치 등의 상태 정보 표시
- **스타일**: 색상 반전 (A_REVERSE)
- **구현**: `update_status()` 함수 (text.c)

### Level 2: 편집영역 (Edit Area)
- **위치**: 화면 중간 (line 1 ~ LINES-2)
- **기능**: 텍스트 편집 영역
- **구현**: `print_page()` 함수 (page.c)
- **특징**:
  - 사용자가 텍스트를 입력하고 편집하는 메인 영역
  - Wide character(한글 등) 지원
  - 커서 이동 및 텍스트 조작

### Level 3: 메시지창 (Message Bar)
- **위치**: 화면 맨 아래줄 (line LINES-1)
- **기능**: 사용자 메시지 및 단축키 안내 표시
- **스타일**: 색상 반전 (A_REVERSE)
- **구현**: `update_message()` 함수 (text.c)
- **예시**: "Ctrl+Q: Quit | Ctrl+S: Save | Ctrl+W: Save As"

## 화면 구성

```
┌─────────────────────────────────────────┐
│ Level 1: 상태창 (Status Bar)           │ ← line 0
├─────────────────────────────────────────┤
│                                         │
│                                         │
│ Level 2: 편집영역 (Edit Area)          │ ← line 1 ~ LINES-2
│                                         │
│                                         │
├─────────────────────────────────────────┤
│ Level 3: 메시지창 (Message Bar)        │ ← line LINES-1
└─────────────────────────────────────────┘
```

## WIN_SIZE 정의

- `WIN_SIZE = LINES - 2`
- 상태창(1줄)과 메시지창(1줄)을 제외한 편집 가능 영역의 크기

## 관련 코드

- **page.h**: `#define WIN_SIZE (LINES - 2)`
- **text.c**:
  - `update_status()`: Level 1 업데이트
  - `update_message()`: Level 3 업데이트
  - 메인 루프: Level 2 편집 처리
