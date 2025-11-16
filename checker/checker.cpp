#include "checker_utils.h"

const int TIME_LIMIT_SECONDS = 120;
const int MAX_TIME_LIMIT_SECONDS = 600;

const int MAX_PART_WITNESS_LENGTH = 10'000;

///daca raspunsul participantului este acceptat, intorc (tip raspuns participant: "dfa" sau "regex", marimea raspunsului lui - nr stari automat sau lg regex).
std::optional<int> evaluateOutput(std::string testInput, std::ifstream &fin, std::ifstream &fout, std::ifstream &participant) {
#define BYE(bye_str) { std::cout << bye_str << '\n'; return std::nullopt; }
#define CHECK_READ_PAIR(x) if (!(x).second.empty()) BYE((x).second)
#define CHECK_SIGMA(sigma, str) { for (char ch: str) if (sigma.find(ch) == std::string::npos) BYE("Pariticipant's string " + str + "contains a character not in Sigma: " + ch) }

    std::string finish_last;
    std::vector<std::string> allowed_yn = {"YES", "NO"};

    std::string test_type, sigma; fin >> test_type >> sigma;

    if (test_type == "MEMBERSHIP") {
        std::getline(fin, finish_last);
        std::string lang; std::getline(fin, lang);
        int cnt_tests; fin >> cnt_tests;

        for (int t = 1; t <= cnt_tests; t++) {
            std::string ans, part_ans;
            fout >> ans;
            auto tmp = readString(participant, allowed_yn, "part_ans"); CHECK_READ_PAIR(tmp)
            part_ans = tmp.first;

            if (ans != part_ans) BYE("MEMBERSHIP query #" + std::to_string(t) + ": expected answer " + ans + ", but participant wrote " + part_ans)
        }
    } else {
        ///test_type == "EQUIVALENCE". posibil sa nu pot deduce doar din cached daca e corect raspunsul.
        std::string ans, part_ans;
        fout >> ans;
        auto tmp = readString(participant, allowed_yn, "part_ans"); CHECK_READ_PAIR(tmp)
        part_ans = tmp.first;
        
        if (ans != part_ans) BYE("EQUIVALENCE expected answer " + ans + ", but participant wrote " + part_ans)

        if (ans == "NO") {
            std::string witness, part_witness;
            
            std::getline(fout, finish_last);
            std::getline(participant, finish_last);

            std::getline(fout, witness);
            while (!witness.empty() && witness.back() == '\n') witness.pop_back();

            std::getline(participant, part_witness); CHECK_SIGMA(sigma, part_witness)
            while (!part_witness.empty() && part_witness.back() == '\n') part_witness.pop_back();

            std::array<std::string, 2> member_verdicts, part_member_verdicts;
            fout >> member_verdicts[0] >> member_verdicts[1];
            tmp = readString(participant, allowed_yn, "part_member_verdicts[0]"); CHECK_READ_PAIR(tmp)
            part_member_verdicts[0] = tmp.first;
            tmp = readString(participant, allowed_yn, "part_member_verdicts[1]"); CHECK_READ_PAIR(tmp)
            part_member_verdicts[1] = tmp.first;

            if (part_member_verdicts[0] == part_member_verdicts[1]) {
                BYE(
                    std::string("EQUIVALENCE participant says languages aren't equivalent, but asserts that ") +
                    std::string("the given witness has the same truth value for both languages: ") + part_member_verdicts[0]
                )
            }

            if (witness != part_witness) {
                ///nu pot folosi raspunsul cache-uit, apelez e.g. python3 checker_verify_uncached.py ../tests_equivalence_small/input8.txt 'nush' NO YES.
                if (part_witness.size() > MAX_PART_WITNESS_LENGTH) BYE("EQUIVALENCE part_witness too large.")

                if (access("checker_verify_uncached.py", F_OK) == 0) {
                    FILE *pipe = popen((
                        std::string("python3 checker_verify_uncached.py ") + testInput + std::string(" '") + part_witness + std::string("' ") + part_member_verdicts[0] + std::string(" ") + part_member_verdicts[1]
                    ).c_str(), "r");

                    if (!pipe) BYE("EQUIVALENCE couldn't run checker_verify_uncached.py.")

                    std::string unc_out; char buffer[128];
                    while (fgets(buffer, sizeof(buffer), pipe) != NULL) unc_out += buffer;
                    pclose(pipe);

                    std::array<std::string, 2> unc_member_verdicts = {unc_out[1] == 'Y'? "YES": "NO", unc_out[2] == 'Y'? "YES": "NO"};
                    if (unc_out[0] == '0') BYE(
                        std::string("EQUIVALENCE checker_verify_uncached gives Wrong Answer: the correct verdicts for your witness were (") +
                        unc_member_verdicts[0] + ", " + unc_member_verdicts[1] + std::string("), but you gave (") +
                        part_member_verdicts[0] + ", " + part_member_verdicts[1] + std::string(") instead.")
                    )
                } else {
                    BYE("EQUIVALENCE sorry! Your witness is different from our cached one, so you have to submit on vmchecker to check this test.")
                }
            } else {
                for (int i = 0; i < 2; i++) {
                    if (member_verdicts[i] != part_member_verdicts[i]) {
                        BYE(
                            std::string("EQUIVALENCE participant gives a wrong verdict for membership to language no. ") + std::to_string(i+1) +
                            std::string(": ") + part_member_verdicts[i] + std::string(", expected ") + member_verdicts[i]
                        );
                    }
                }
            }

        }
    }

#undef CHECK_SIGMA
#undef CHECK_READ_PAIR
#undef BYE

    return std::optional<int>(1);
}

int main(int argc, char **argv) {
    ///maresc dimensiunea stivei la 256MB.
    struct rlimit rl;
    const rlim_t kStackSize = 256L * 1024L * 1024L;
    assert(!getrlimit(RLIMIT_STACK, &rl));
    rl.rlim_cur = kStackSize;
    assert(!setrlimit(RLIMIT_STACK, &rl));

    if (argc != 3) {
        std::cerr << "usage: ./checker <..locatie checker_info.txt..> <..director makefile cod de testat..>" << '\n';
        std::cerr << "ex ./checker checker_info.txt ../implementare_uva/" << '\n';
        return 0;
    }

    std::string implLoc(argv[2]);
    assert(implLoc.back() == '/');

    system((std::string("make --no-print-directory -C ") + implLoc + " build").c_str()); ///compilez codul participantului.

    std::ifstream checkerInfo(argv[1]);
    assert(checkerInfo.is_open());

    double maxTimeLeft = MAX_TIME_LIMIT_SECONDS;
    double scor = 0;
    std::string checkerLine;

    while (std::getline(checkerInfo, checkerLine)) {
        if (!checkerLine.empty() && checkerLine[0] != '#') {
            boost::tokenizer<boost::char_separator<char>> tokenizer(checkerLine, boost::char_separator<char>(" \n"));

            std::vector<std::string> tokens;
            for (const std::string &tok: tokenizer) {
                tokens.push_back(tok);
            }

            std::string &testInput = tokens[0], &testOutput = tokens[1];
            int scorNow = atoi(tokens[2].c_str());

            ///copiez inputul testului in input.txt.
            system((std::string("cp ") + testInput + " " + implLoc + "input.txt").c_str());

            std::cout << "running test " << testInput << ":\n";

            ///rulez codul participantului.
            int timeLimitParticipant = std::max(1, std::min(TIME_LIMIT_SECONDS, (int)maxTimeLeft));

            auto start = std::chrono::steady_clock::now();
            int retVal = system((std::string("timeout ") +
                                std::to_string(timeLimitParticipant) +
                                std::string(" make --no-print-directory -C ") + implLoc + " run").c_str());

            double timePassed = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count() / 1e6;
            maxTimeLeft -= timePassed;

            if (retVal == 124) {
                std::cout << "(" << testInput << ") time limit of " << TIME_LIMIT_SECONDS << " s exceeded.\n";
            } else if (retVal != 0) {
                std::cout << "(" << testInput << ") participant's process ended unexpectedly with retVal = " << retVal << '\n';
                std::cout << "(" << testInput << ") process ran for: " << timePassed << " s.\n";
            } else {
                std::cout << "(" << testInput << ") process ran for: " << timePassed << " s.\n";

                std::ifstream fin(testInput);
                std::ifstream fout(testOutput);
                std::ifstream participant(implLoc + "output.txt");

                std::optional<int> evalAns = evaluateOutput(testInput, fin, fout, participant);
                int testScore = 0;

                if (evalAns.has_value()) {
                    testScore = scorNow;
                }

                std::cout << "(" << testInput << ") current test score: " << testScore << '\n';
                scor += testScore;
            }

            ///sterg input.txt, output.txt
            system((std::string("rm ") + implLoc + "input.txt").c_str());
            system((std::string("rm ") + implLoc + "output.txt").c_str());

            std::cout << "partial score after " << testInput << ": " << "Total: " << scor << "/120\n";
            std::cout << "time left till timeout: " << maxTimeLeft << '\n' << std::flush;
        }
    }

    ///sterg executabilul participantului.
    system((std::string("make --no-print-directory -C ") + implLoc + " clean").c_str());

    std::cout << "Total: " << scor << "/120\n" << std::flush;

    return 0;
}
