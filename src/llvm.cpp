#include <compiler/llvm.h>

std::string getTargetTriple()
{
#if defined(_WIN32)
    return "x86_64-pc-windows-msvc";
#elif defined(__linux__)
    return "x86_64-pc-linux-gnu";
#else
    return "x86_64-unknown-unknown";
#endif
}

void addRuntimeErrors(std::string &ir)
{
    ir += R"(@div_by_zero_msg = private unnamed_addr constant [33 x i8] c"Runtime Error: Division by zero\0A\00", align 1

define void @print_runtime_error(ptr %msg) {
    call i32 (ptr, ...) @printf(ptr %msg)
    ret void
})";
}

void addPrintFunctions(std::string &ir)
{
    ir += R"(declare i32 @printf(ptr, ...)

@char_fmt = private unnamed_addr constant [3 x i8] c"%c\00", align 1
@int_fmt    = private unnamed_addr constant [3 x i8] c"%d\00", align 1
@double_fmt = private unnamed_addr constant [4 x i8] c"%lf\00", align 1

define void @print_char(i8 %val) {
    %val_ext = zext i8 %val to i32
    %nl_ext = zext i8 10 to i32    
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %val_ext)
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %nl_ext)
    ret void
}

define void @print_char_end(i8 %val1, i8 %val2) {
    %val1_ext = zext i8 %val1 to i32    
    %val2_ext = zext i8 %val2 to i32    
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %val1_ext)
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %val2_ext)
    ret void
}

define void @print_int(i32 %val) {
    call i32 (ptr, ...) @printf(ptr @int_fmt, i32 %val)

    %nl_ext = zext i8 10 to i32
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %nl_ext)

    ret void
}

define void @print_int_end(i32 %val1, i8 %val2) {
    call i32 (ptr, ...) @printf(ptr @int_fmt, i32 %val1)

    %val2_ext = zext i8 %val2 to i32
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %val2_ext)

    ret void
}

define void @print_double(double %val) {
    call i32 (ptr, ...) @printf(ptr @double_fmt, double %val)

    %nl_ext = zext i8 10 to i32
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %nl_ext)
    
    ret void
}

define void @print_double_end(double %val1, i8 %val2) {
    call i32 (ptr, ...) @printf(ptr @double_fmt, double %val1)

    %val2_ext = zext i8 %val2 to i32
    call i32 (ptr, ...) @printf(ptr @char_fmt, i32 %val2_ext)

    ret void
}
)";
}

void addExponentFunctions(std::string &ir)
{
    ir += R"(
declare double @llvm.pow.f64(double, double)

define i64 @pow_int(i64 %base, i64 %exp) {
entry:
    %cmp_zero = icmp sle i64 %exp, 0
    br i1 %cmp_zero, label %exit, label %loop

loop:
    %res = phi i64 [ 1, %entry ], [ %res_mul, %loop ]
    %i = phi i64 [ 0, %entry ], [ %i_next, %loop ]
    
    %res_mul = mul i64 %res, %base
    %i_next = add i64 %i, 1
    
    %done = icmp eq i64 %i_next, %exp
    br i1 %done, label %exit, label %loop

exit:
    %final = phi i64 [ 1, %entry ], [ %res_mul, %loop ]
    ret i64 %final
}

define double @pow_double(double %base, double %exp) {
entry:
    ; Perform the power calculation using the intrinsic
    %result = call double @llvm.pow.f64(double %base, double %exp)
    ret double %result
}
)";
}

void addExitFunction(std::string &ir)
{
#if defined(_WIN32)
    ir += R"(declare void @ExitProcess(i32)

define void @myst_exit(i64 %status) {
    ; Cast the 64-bit status down to a 32-bit integer for Windows
    %status32 = trunc i64 %status to i32
    
    ; Call Windows ExitProcess
    call void @ExitProcess(i32 %status32)
    unreachable
}
)";
#else
    ir += R"(declare i32 @fflush(ptr)

define void @myst_exit(i64 %status) {
    ; Flush stdout (NULL flushes all output streams in C's fflush)
    call i32 @fflush(ptr null)
    
    ; Then execute the raw exit syscall
    call void asm sideeffect "syscall", "{rax},{rdi},~{dirflag},~{fpsr},~{flags},~{memory}" (
        i64 60,
        i64 %status
    )
    unreachable
}
)";
#endif
}

std::pair<std::string, int> execCommand(const std::string &cmd)
{
    std::array<char, 128> buffer;
    std::string result;

    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe)
    {
        throw std::runtime_error("popen() failed!");
    }

    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr)
    {
        result += buffer.data();
    }

    int status = pclose(pipe);
    return {result, status};
}

void LLVM::mapToIR(std::vector<std::unique_ptr<AbstractSyntaxTree>> &asts, const std::string &outputFile)
{
    LLVMInfo tempVars = LLVMInfo();

    std::ofstream tempFile(outputFile + ".ll");
    if (!tempFile.is_open())
    {
        std::cerr << "\033[31m";
        std::cerr << "Error: ";
        std::cerr << "\033[0m";
        std::cout << "Couldn't open intermediate artifact." << std::endl;
    }

    std::string ir;
    addExitFunction(ir);
    addRuntimeErrors(ir);
    addPrintFunctions(ir);
    addExponentFunctions(ir);
    std::vector<std::string> imports;

    for (std::unique_ptr<AbstractSyntaxTree> &ast : asts)
    {
        if (ast->isImported())
            imports.insert(imports.begin(), ast->getRoot()->getFileNameWDots());

        std::string prefix = "";
        if (ast->isImported())
            prefix = "." + ast->getRoot()->getFileNameWDots() + ".";

        for (int i = 0; i < ast->getImports().size(); i++)
        {
            std::string import = ast->getImports()[i];
            std::string importWDots = "";
            for (int j = 0; j < import.size() - 3; j++)
            {
                if (import[j] == '/' || import[j] == '\\')
                    importWDots += '.';
                else if (import[j] != ':')
                    importWDots += import[j];
            }

            tempVars.addPrefix(ast->getPrefixes()[i], importWDots);
        }

        for (std::unique_ptr<Node> &node : ast->getRoot()->getChildren())
        {
            if (auto *bundle = dynamic_cast<BundleNode *>(node.get()))
            {
                std::vector<std::string> bundleVariables;
                for (IdentifierNode *var : bundle->getVariables())
                    bundleVariables.push_back(var->getName());

                tempVars.addBundle(bundle->getName(), bundleVariables);
                bundle->mapToIR(ir, tempVars, false, prefix);
            }
            else if (auto *function = dynamic_cast<FuncNode *>(node.get()))
                function->mapToIR(ir, tempVars, false, prefix);
        }

        auto *global = static_cast<BlockNode *>(ast->getRoot()->getGlobalCode().get());
        global->mapToGlobalIR(ir, tempVars, prefix);

        if (ast->isImported())
            global->mapToIR(ir, tempVars, true, prefix);
        else
            global->mapImportsToIR(ir, tempVars, true, imports);
    }

    tempFile << "target triple = \"" << getTargetTriple() << "\"\n\n";
    tempFile << ir;
    tempFile.close();
}

void LLVM::generateExecutable(const std::string &outputFile, bool keepIr)
{
#if defined(_WIN32)
    std::string cmd = "clang -Wno-override-module " + outputFile + ".ll -o " + outputFile + ".exe";
#else
    std::string cmd = "clang -Wno-override-module " + outputFile + ".ll -o " + outputFile + " -lm";
#endif

    auto [output, exitStatus] = execCommand(cmd);

    // If Clang produced output (warnings or errors), print it
    if (!output.empty())
        std::cout << output;

    // Check if Clang failed (non-zero exit status)
    if (exitStatus != 0)
        throw std::runtime_error("Clang compilation failed with exit code: " + std::to_string(exitStatus));

    // Clean up the temporary IR file unless the keep flag is set
    if (!keepIr)
        std::filesystem::remove(outputFile + ".ll");
    else
        std::cout << "[Myst] Keeping intermediate IR file: " << outputFile << ".ll\n";
}