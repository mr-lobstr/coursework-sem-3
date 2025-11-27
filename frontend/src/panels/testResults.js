import { useEffect, useState } from "react";

import {
    getGroupResults,
    getGroupAvgResults,
    getTestAvgResults,
    getGroupAvgTime,
    getTestAvgTime
} from "../api/results";

import { getCourseGroups } from "../api/courses";
import { getUserById } from "../api/users";
import { getAttempts } from "../api/attempts";

import StudentAttemptsPanel from "./studentsAttempts";

import "../panels-styles/testResults.css";

export default function TestResults({ courseId, test }) {
    const testId = test.id;

    const [groups, setGroups] = useState([]);
    const [selectedGroup, setSelectedGroup] = useState("all");

    const [avg, setAvg] = useState(null);
    const [avgTime, setAvgTime] = useState(null);

    const [students, setStudents] = useState([]);
    const [loadingStudents, setLoadingStudents] = useState(false);

    const [selectedStudent, setSelectedStudent] = useState(null);
    const [selectedStudentName, setSelectedStudentName] = useState(null);
    const [studentAttempts, setStudentAttempts] = useState(null);

    /* === LOAD GROUPS === */
    useEffect(() => {
        const loadGroups = async () => {
            try {
                const gr = await getCourseGroups(courseId);
                setGroups(gr);
            } catch (e) {
                console.error("Ошибка загрузки групп:", e);
            }
        };
        loadGroups();
    }, [courseId]);

    /* === LOAD AVERAGE RESULTS === */
    useEffect(() => {
        const loadAvg = async () => {
            try {
                if (selectedGroup === "all") {
                    const a = await getTestAvgResults(courseId, testId);
                    const t = await getTestAvgTime(courseId, testId);
                    setAvg(a);
                    setAvgTime(t);
                } else {
                    const a = await getGroupAvgResults(courseId, testId, selectedGroup);
                    const t = await getGroupAvgTime(courseId, testId, selectedGroup);
                    setAvg(a);
                    setAvgTime(t);
                }
            } catch (e) {
                console.error("Ошибка загрузки средних:", e);
            }
        };
        loadAvg();
    }, [courseId, testId, selectedGroup]);

    /* === LOAD STUDENTS OF GROUP === */
    useEffect(() => {
        if (selectedGroup === "all") {
            setStudents([]);
            return;
        }

        const load = async () => {
            setLoadingStudents(true);
            try {
                const res = await getGroupResults(courseId, testId, selectedGroup);

                const withNames = [];
                for (const r of res) {
                    const u = await getUserById(r.user_id);

                    const fullName = [
                        u.surname,
                        u.name,
                        u.middle_name || ""
                    ].join(" ").trim();

                    withNames.push({
                        ...r,
                        name: fullName
                    });
                }
                setStudents(withNames);
            } catch (e) {
                console.error("Ошибка загрузки студентов группы:", e);
            } finally {
                setLoadingStudents(false);
            }
        };

        load();
    }, [selectedGroup, courseId, testId]);

    /* === OPEN STUDENT ATTEMPTS === */
    const openStudentAttempts = async (st) => {
        try {
            setSelectedStudent(st.user_id);
            setSelectedStudentName(st.name);

            const attempts = await getAttempts(courseId, testId, st.user_id);
            setStudentAttempts(attempts);
        } catch (e) {
            console.error("Ошибка загрузки попыток:", e);
        }
    };

    const backToList = () => {
        setSelectedStudent(null);
        setSelectedStudentName(null);
        setStudentAttempts(null);
    };

    /* === STUDENT ATTEMPTS VIEW === */
    if (selectedStudent) {
        return (
            <div className="tr-student-view">
                <div className="tr-student-header">
                    <button className="tr-back-btn" onClick={backToList}>
                        ← Назад
                    </button>
                    <div className="tr-student-name">{selectedStudentName}</div>
                </div>

                <StudentAttemptsPanel
                    courseId={courseId}
                    test={test}                // ← ВОТ ЭТО ВАЖНО
                    testId={testId}
                    studentId={selectedStudent}
                    attempts={studentAttempts}
                />

            </div>
        );
    }

    /* === MAIN VIEW === */
    return (
        <div className="tr-wrapper">

            {/* TOP BAR */}
            <div className="tr-top-row">

                {/* AVG RESULT */}
                <div className="tr-box">
                    <div className="tr-box-title">Средний результат</div>

                    {avg && avg.avg_percentage != null && avg.avg_points != null ? (
                        <div className="tr-box-value">
                            {avg.avg_percentage}% • {avg.avg_points}/{test.max_points}
                        </div>
                    ) : (
                        <div className="tr-box-value tr-empty">нет информации</div>
                    )}
                </div>

                {/* AVG TIME */}
                <div className="tr-box">
                    <div className="tr-box-title">Среднее время</div>

                    {avgTime && avgTime.avg_minutes != null && avgTime.avg_seconds != null ? (
                        <div className="tr-box-value">
                            {avgTime.avg_minutes} мин • {avgTime.avg_seconds} сек
                        </div>
                    ) : (
                        <div className="tr-box-value tr-empty">нет информации</div>
                    )}
                </div>

                {/* GROUP SELECT */}
                <div className="tr-select-wrapper">
                    <select
                        className="tr-select"
                        value={selectedGroup}
                        onChange={(e) => setSelectedGroup(e.target.value)}
                    >
                        <option value="all">Все группы</option>

                        {groups.map((g) => (
                            <option key={g.id} value={g.id}>
                                {g.name}
                            </option>
                        ))}
                    </select>
                </div>
            </div>

            {/* STUDENTS OF GROUP */}
            {selectedGroup !== "all" && (
                <div className="tr-students-list">

                    {loadingStudents && <div className="tr-loading">Загрузка...</div>}

                    {!loadingStudents && students.map((s, index) => (
                        <div
                            key={index}
                            className="tr-student-card"
                            onClick={() => openStudentAttempts(s)}
                        >
                            <span className="tr-student-name-inline">{s.name}</span>
                            <span className="tr-sep">•</span>
                            <span className="tr-val">{s.points}/{s.max_points}</span>
                            <span className="tr-sep">•</span>
                            <span className="tr-val">{Math.round(s.percentage)}%</span>
                        </div>
                    ))}

                    {!loadingStudents && students.length === 0 && (
                        <div className="tr-empty">нет информации</div>
                    )}
                </div>
            )}
        </div>
    );
}
