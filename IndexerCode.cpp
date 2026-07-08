    #include <iostream>
    #include <fstream>
    #include <sstream>
    #include <string>
    #include <unordered_map>
    #include <vector>
    #include <algorithm>
    #include <stdexcept>
    #include <chrono>
    #include <cctype>
    #include <cstring>

    // base class for reading input - either from file or string
    class BaseReader {
    public:
        virtual bool open(const std::string& path) = 0;
        virtual bool readChunk(char* buf, size_t sz, size_t& nRead) = 0;
        virtual void close() = 0;
        virtual bool isOpen() const = 0;
        virtual ~BaseReader() {}
    };

    // reads from actual file on disk, buffered
    class BufferedFileReader : public BaseReader {
    private:
        std::ifstream fs;
        std::string fpath;

    public:
        BufferedFileReader() {}

        bool open(const std::string& path) override {
            fpath = path;
            fs.open(path, std::ios::binary);
            return fs.is_open();
        }

        bool readChunk(char* buf, size_t sz, size_t& nRead) override {
            if (!fs.is_open() || fs.eof()) {
                nRead = 0;
                return false;
            }
            fs.read(buf, sz);
            nRead = static_cast<size_t>(fs.gcount());
            return nRead > 0;
        }

        void close() override {
            if (fs.is_open())
                fs.close();
        }

        bool isOpen() const override {
            return fs.is_open();
        }

        ~BufferedFileReader() override {
            close();
        }
    };

    // reads from a string instead of a file - useful for testing
    class StringReader : public BaseReader {
    private:
        std::string content;
        size_t curPos;
        bool isReady;

    public:
        StringReader(const std::string& s) : content(s), curPos(0), isReady(false) {}

        bool open(const std::string& /*unused*/) override {
            curPos = 0;
            isReady = true;
            return true;
        }

        bool readChunk(char* buf, size_t sz, size_t& nRead) override {
            if (!isReady || curPos >= content.size()) {
                nRead = 0;
                return false;
            }
            size_t left = content.size() - curPos;
            nRead = std::min(sz, left);
            std::memcpy(buf, content.c_str() + curPos, nRead);
            curPos += nRead;
            return nRead > 0;
        }

        void close() override { isReady = false; }
        bool isOpen() const override { return isReady; }
    };

    // splits text into lowercase alphanumeric tokens
    // also handles the case where a word is cut off between two chunks
    class Tokenizer {
    private:
        std::string leftover; // part of a word from the previous chunk

    public:
        Tokenizer() : leftover("") {}

        void reset() { leftover = ""; }

        // tokenize a raw buffer chunk
        std::vector<std::string> tokenize(const char* buf, size_t len, bool lastChunk) {
            std::vector<std::string> result;
            std::string word = leftover;
            leftover = "";

            for (size_t i = 0; i < len; i++) {
                char ch = buf[i];
                if (std::isalnum(static_cast<unsigned char>(ch))) {
                    word += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                } else {
                    if (!word.empty()) {
                        result.push_back(word);
                        word.clear();
                    }
                }
            }

            // if there's something left at the end
            if (!word.empty()) {
                if (lastChunk) {
                    result.push_back(word);
                } else {
                    leftover = word; // carry it over to next chunk
                }
            }
            return result;
        }

        // overloaded version that takes a string directly
        std::vector<std::string> tokenize(const std::string& text) {
            std::vector<std::string> result;
            std::string word;
            for (char ch : text) {
                if (std::isalnum(static_cast<unsigned char>(ch))) {
                    word += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                } else {
                    if (!word.empty()) {
                        result.push_back(word);
                        word.clear();
                    }
                }
            }
            if (!word.empty()) result.push_back(word);
            return result;
        }
    };

    // generic map to count how often something appears
    template <typename K, typename V>
    class FrequencyMap {
    private:
        std::unordered_map<K, V> table;

    public:
        void increment(const K& key, V amt = 1) {
            table[key] += amt;
        }

        V get(const K& key) const {
            auto it = table.find(key);
            if (it != table.end()) return it->second;
            return V(0);
        }

        const std::unordered_map<K, V>& getAll() const {
            return table;
        }

        size_t size() const { return table.size(); }
        void clear() { table.clear(); }
    };

    // stores word frequency data for multiple versions of a file
    class VersionedIndex {
    private:
        // version name -> its word frequency map
        std::unordered_map<std::string, FrequencyMap<std::string, int>> versionMap;

    public:
        void addVersion(const std::string& vname) {
            if (versionMap.find(vname) == versionMap.end()) {
                versionMap[vname] = FrequencyMap<std::string, int>();
            }
        }

        void recordWord(const std::string& vname, const std::string& w) {
            versionMap[vname].increment(w);
        }

        bool hasVersion(const std::string& vname) const {
            return versionMap.find(vname) != versionMap.end();
        }

        int getWordCount(const std::string& vname, const std::string& w) const {
            auto it = versionMap.find(vname);
            if (it == versionMap.end()) return 0;
            return it->second.get(w);
        }

        const FrequencyMap<std::string, int>* getFreqMap(const std::string& vname) const {
            auto it = versionMap.find(vname);
            if (it == versionMap.end()) return nullptr;
            return &it->second;
        }
    };

    // handles all query types: word count, diff between versions, and top-k
    class QueryProcessor {
    private:
        const VersionedIndex& idx;

    public:
        QueryProcessor(const VersionedIndex& index) : idx(index) {}

        // look up how many times a word appears in a version
        void runWordQuery(const std::string& ver, const std::string& w) const {
            if (!idx.hasVersion(ver)) {
                throw std::runtime_error("Version not found: " + ver);
            }
            // lowercase the word before searching
            std::string lw = w;
            for (char& c : lw) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            int cnt = idx.getWordCount(ver, lw);
            std::cout << "Version      : " << ver << "\n";
            std::cout << "Word         : " << lw << "\n";
            std::cout << "Frequency    : " << cnt << "\n";
        }

        // compare word frequency between two versions
        void runDiffQuery(const std::string& ver1, const std::string& ver2, const std::string& w) const {
            if (!idx.hasVersion(ver1)) throw std::runtime_error("Version not found: " + ver1);
            if (!idx.hasVersion(ver2)) throw std::runtime_error("Version not found: " + ver2);

            std::string lw = w;
            for (char& c : lw) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            int cnt1 = idx.getWordCount(ver1, lw);
            int cnt2 = idx.getWordCount(ver2, lw);
            int delta = cnt2 - cnt1;

            std::cout << "Version 1    : " << ver1 << " (count: " << cnt1 << ")\n";
            std::cout << "Version 2    : " << ver2 << " (count: " << cnt2 << ")\n";
            std::cout << "Word         : " << lw << "\n";
            std::cout << "Difference   : " << delta << " (" << ver2 << " - " << ver1 << ")\n";
        }

        // print the top k most frequent words in a version
        void runTopKQuery(const std::string& ver, int k) const {
            if (!idx.hasVersion(ver)) {
                throw std::runtime_error("Version not found: " + ver);
            }
            const FrequencyMap<std::string, int>* fmap = idx.getFreqMap(ver);
            if (!fmap) throw std::runtime_error("Index unavailable for version: " + ver);

            const auto& allWords = fmap->getAll();

            // copy into a vector so we can sort it
            std::vector<std::pair<std::string, int>> wordList(allWords.begin(), allWords.end());
            std::sort(wordList.begin(), wordList.end(),
                [](const std::pair<std::string,int>& a, const std::pair<std::string,int>& b) {
                    if (a.second != b.second) return a.second > b.second;
                    return a.first < b.first; // tie-break alphabetically
                });

            std::cout << "Version      : " << ver << "\n";
            std::cout << "Top-" << k << " words:\n";
            int lim = std::min(k, (int)wordList.size());
            for (int i = 0; i < lim; i++) {
                std::cout << "  " << (i + 1) << ". " << wordList[i].first
                        << " : " << wordList[i].second << "\n";
            }
        }
    };

    // reads the file in chunks and builds the word frequency index for a given version
    void buildIndex(BaseReader& reader, const std::string& filePath,
                    const std::string& vname, VersionedIndex& index,
                    size_t chunkSize) {
        if (!reader.open(filePath)) {
            throw std::runtime_error("Cannot open file: " + filePath);
        }

        index.addVersion(vname);

        Tokenizer tok;
        tok.reset();

        std::vector<char> buf(chunkSize);
        size_t nRead = 0;

        while (true) {
            bool ok = reader.readChunk(buf.data(), chunkSize, nRead);
            if (!ok || nRead == 0) {
                // flush whatever's still in the tokenizer's leftover
                auto tokens = tok.tokenize(buf.data(), 0, true);
                for (const auto& t : tokens) index.recordWord(vname, t);
                break;
            }
            bool isLast = (nRead < chunkSize);
            auto tokens = tok.tokenize(buf.data(), nRead, isLast);
            for (const auto& t : tokens) index.recordWord(vname, t);
            if (isLast) break;
        }

        reader.close();
    }

    // struct to hold all parsed command line arguments
    struct Args {
        std::string file1, file2;
        std::string ver1, ver2;
        std::string queryType;
        std::string searchWord;
        int bufKB = 512;
        int topK = 10;
        bool diffMode = false;
    };

    // parse argv into an Args struct
    Args parseArgs(int argc, char* argv[]) {
        Args args;
        for (int i = 1; i < argc; i++) {
            std::string flag = argv[i];
            if (i + 1 >= argc) continue;
            std::string val = argv[i + 1];

            if      (flag == "--file")     { args.file1 = val; i++; }
            else if (flag == "--file1")    { args.file1 = val; args.diffMode = true; i++; }
            else if (flag == "--file2")    { args.file2 = val; i++; }
            else if (flag == "--version")  { args.ver1 = val; i++; }
            else if (flag == "--version1") { args.ver1 = val; i++; }
            else if (flag == "--version2") { args.ver2 = val; i++; }
            else if (flag == "--buffer")   { args.bufKB = std::stoi(val); i++; }
            else if (flag == "--query")    { args.queryType = val; i++; }
            else if (flag == "--word")     { args.searchWord = val; i++; }
            else if (flag == "--top")      { args.topK = std::stoi(val); i++; }
        }
        return args;
    }

    int main(int argc, char* argv[]) {
        // track how long the whole thing takes
        auto tStart = std::chrono::high_resolution_clock::now();

        try {
            if (argc < 2) {
                std::cerr << "Usage:\n";
                std::cerr << "  Word query: ./analyzer --file <path> --version <name> --buffer <kb> --query word --word <token>\n";
                std::cerr << "  Top-K:      ./analyzer --file <path> --version <name> --buffer <kb> --query top --top <k>\n";
                std::cerr << "  Diff:       ./analyzer --file1 <path> --version1 <name> --file2 <path> --version2 <name> --buffer <kb> --query diff --word <token>\n";
                return 1;
            }

            Args args = parseArgs(argc, argv);

            // buffer has to be between 256 and 1024 KB
            if (args.bufKB < 256 || args.bufKB > 1024) {
                throw std::invalid_argument("Buffer size must be between 256 KB and 1024 KB.");
            }

            size_t chunkBytes = static_cast<size_t>(args.bufKB) * 1024;

            VersionedIndex index;

            if (args.file1.empty()) throw std::invalid_argument("No input file specified.");
            if (args.ver1.empty())  throw std::invalid_argument("No version name specified.");

            {
                BufferedFileReader r1;
                buildIndex(r1, args.file1, args.ver1, index, chunkBytes);
            }

            // only build second index if we're doing a diff
            if (args.diffMode || args.queryType == "diff") {
                if (args.file2.empty()) throw std::invalid_argument("--file2 required for diff query.");
                if (args.ver2.empty())  throw std::invalid_argument("--version2 required for diff query.");
                BufferedFileReader r2;
                buildIndex(r2, args.file2, args.ver2, index, chunkBytes);
            }

            QueryProcessor qp(index);

            std::cout << "========================================\n";
            std::cout << "  Versioned File Indexer - CS253\n";
            std::cout << "========================================\n";
            std::cout << "Buffer Size  : " << args.bufKB << " KB\n";

            if (args.queryType == "word") {
                if (args.searchWord.empty()) throw std::invalid_argument("--word required for word query.");
                qp.runWordQuery(args.ver1, args.searchWord);
            } else if (args.queryType == "top") {
                qp.runTopKQuery(args.ver1, args.topK);
            } else if (args.queryType == "diff") {
                if (args.searchWord.empty()) throw std::invalid_argument("--word required for diff query.");
                qp.runDiffQuery(args.ver1, args.ver2, args.searchWord);
            } else {
                throw std::invalid_argument("Unknown query type: " + args.queryType + ". Use word | top | diff");
            }

            auto tEnd = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed = tEnd - tStart;
            std::cout << "Execution Time: " << elapsed.count() << " seconds\n";
            std::cout << "========================================\n";

        } catch (const std::exception& e) {
            std::cerr << "[ERROR] " << e.what() << "\n";
            return 1;
        }

        return 0;
    }