# 🧠 C Two-Pass Assembler (System Programming Lab – 20465)

A complete **two-pass assembler**, implemented in **ANSI C**, for a simulated computer defined in the *System Programming Laboratory (course 20465, Open University of Israel)*.
The assembler translates symbolic assembly code into machine language (`.ob`), manages macros, symbol resolution, and generates external and entry symbol tables (`.ext`, `.ent`).

---

## 🚀 Overview

This project implements an assembler for a simplified computer model with:

* 8 general-purpose registers (`r0–r7`)
* 14-bit words
* Separate **code** and **data** memory segments
* Instruction set of 16 operations
* Four **addressing modes** (immediate, direct, index, register)

The assembler performs:

1. **Macro Preprocessing**
2. **First Pass** – builds symbol & constant tables
3. **Second Pass** – encodes machine code
4. **Output Generation** – creates `.ob`, `.ext`, `.ent` files

---

## 🧩 Features

* Full support for **16 opcodes** (`mov`, `add`, `sub`, `lea`, `cmp`, `prn`, etc.)
* **Four addressing modes:** immediate (`#`), direct (label), index (`LABEL[3]`), and register (`r3`)
* **Preprocessor** for expanding macros (`mcr` / `endmcr`)
* **Symbol Table** built using a **trie** for efficient lookup
* **Syntax Tree** for instruction parsing and structure validation
* **Error reporting** with line numbers and descriptive messages
* **Output file generation** in Open University format

---

## ⚙️ Project Structure

``` 
.
├── compiler/                # Two-pass assembler logic
│   ├── compiler.h
│   ├── first_pass.c
│   └── second_pass.c
│
├── data_structures/         # Core structures
│   ├── syntax_tree.c/.h     # Instruction syntax and node definitions
│   └── trie.c/.h            # Trie for symbol table implementation
│
├── main_assembler/          # Entry point and back-end
│   ├── assembler.c          # Main controller
│   ├── back_end.c/.h        # Output generation (.ob/.ext/.ent)
│   └── libraries.h          # Shared macros and constants
│
├── pre_processor/           # Macro preprocessing
│   ├── pre_processor.c/.h
│
├── tests/                   # Input and output examples
│   ├── ps.as                # Valid example
│   ├── invalid1.as          # Syntax error demo
│   ├── invalid2.as          # Semantic error demo
│   ├── ps.am                # Preprocessed source
│   ├── ps.ob                # Object file (machine code)
│   ├── ps.ext               # External symbols
│   └── ps.ent               # Entry points
│
├── test_screenshot/         # Screenshots of successful runs
│   ├── ps_output.png
│   ├── terminal_ps_output.png
│   └── invalid2_output.png
│
├── makefile
├── .gitignore
├── LICENSE
└── README.md
```

---

## 🧱 How It Works

### 🔹 Stage 1: Preprocessor

* Expands macros defined using `mcr` and `endmcr`.
* Outputs `.am` file (macro-free source).

### 🔹 Stage 2: First Pass

* Parses `.am` file line by line.
* Builds:

  * **Symbol table** (labels, data, external references)
  * **Constant definitions** (`.define`)
* Calculates instruction and data sizes.
* Detects:

  * Undefined labels
  * Duplicate symbols
  * Invalid syntax or addressing modes

### 🔹 Stage 3: Second Pass

* Uses symbol table to resolve label addresses.
* Encodes instructions into **14-bit binary words**.
* Marks each word as:

  * `A` (absolute)
  * `R` (relocatable)
  * `E` (external)
* Writes results into the final object (`.ob`) and symbol (`.ext`, `.ent`) files.

### 🔹 Stage 4: Output Generation

For an input file `program.as`, the assembler produces:

| File          | Description                                            |
| ------------- | ------------------------------------------------------ |
| `program.am`  | Preprocessed source (after macro expansion)            |
| `program.ob`  | Encoded machine code in “encrypted base-4” (`* # % !`) |
| `program.ext` | All external symbols and their reference addresses     |
| `program.ent` | All entry symbols defined in the program               |

---

## 📜 Example Run

### Command:


./assembler tests/ps


### Terminal Output:


Starting pre-processing stage for file tests/ps.as.
File tests/ps.as was successfully pre-processed.

Starting first pass stage for file tests/ps.am.
File tests/ps.am was successfully processed in the first pass.

Starting second pass stage for file tests/ps.am.
File tests/ps.am was successfully processed in the second pass.

Starting code generation stage for tests/ps.as

Creating of tests/ps.ob file.
File tests/ps.ob was successfully created.

Creating of tests/ps.ext file.
File tests/ps.ext was successfully created.

Creating of tests/ps.ent file.
File tests/ps.ent was successfully created.

File tests/ps.as was successfully assembled.
All files were processed.


---

## 🧪 Example Output Files

| File         | Purpose                                              |
| ------------ | ---------------------------------------------------- |
| **`ps.ob`**  | Machine code, addresses + encoded words in base-4    |
| **`ps.ent`** | Lists entry labels and their addresses               |
| **`ps.ext`** | Lists external labels and where they were referenced |

Example (simplified):

```
ps.ob
25 11
0100 ****!%*
0101 ***#%**
...
```

---

## 🧠 Technical Highlights

| Concept                    | Implementation                                                                                  |
| -------------------------- | ----------------------------------------------------------------------------------------------- |
| **Two-pass assembler**     | Follows the Open University algorithm (first pass builds symbol table, second generates binary) |
| **Data structure design**  | Uses tries for symbols and syntax trees for parsed instructions                                 |
| **Error handling**         | Prints descriptive messages with line numbers                                                   |
| **Memory mapping**         | Code starts at address 100, data appended afterward                                             |
| **File format compliance** | `.ob`, `.ent`, `.ext` match the assignment’s binary and textual structure                       |
| **ANSI compliance**        | Compiles cleanly under `-ansi -pedantic -Wall`                                                  |

---

## 🧰 Build & Usage

write in terminal: 

### Build
make

### Run
./assembler <file1> [file2 ...]

### Clean
make clean

---


## 📄 License

Released under the **MIT License**.

---

## 👤 Author

**Sergey Babchenko**
B.Sc. Computer Science — Open University of Israel

🔗 [LinkedIn](https://www.linkedin.com/in/sergey-babchenko-b36b0032a/)
