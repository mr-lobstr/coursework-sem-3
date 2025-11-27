import { useEffect, useState } from 'react';
import {
    useParams,
    useNavigate,
    useLocation,
    useSearchParams,
    Link
} from 'react-router-dom';

import { useAuth } from '../context/auth';
import { useAccess } from '../context/access';

import {
    getTestById,
    deleteTest
} from '../api/tests';
import { getCourseById } from '../api/courses';
import { getUserById } from '../api/users';

import {
    getStudentTestAttempts
} from '../api/students';

import {
    getStudentResults
} from '../api/results';

import ErrorMessage from '../components/errorMessage';
import TestEditPanel from '../panels/testEdit';
import TestInfo from '../panels/testInfo';
import TestQuestions from '../panels/questionPanels';
import StudentTestStatusPanel from '../panels/studentTestStatus';
import StudentAttemptsPanel from '../panels/studentsAttempts';
import TestResults from '../panels/testResults';


import { ChevronLeft } from 'lucide-react';

import '../pages-styles/testPage.css';
import '../pages-styles/adminPage.css';

export default function TestPage() {
    const { course_id, test_id } = useParams();
    const { user } = useAuth();
    const { roles, userRoleIs } = useAccess();

    const navigate = useNavigate();
    const location = useLocation();
    const [searchParams] = useSearchParams();

    const activeTab = searchParams.get('tab') || 'test';

    const [test, setTest] = useState(null);
    const [course, setCourse] = useState(null);
    const [author, setAuthor] = useState(null);

    const [attemptsInfo, setAttemptsInfo] = useState(null);
    const [studentResult, setStudentResult] = useState(null);

    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const [showEditPanel, setShowEditPanel] = useState(false);

    const basePath = `/teacher-page/courses/${course_id}/tests/${test_id}`;

    /* === ROLE LOGIC === */
    const isTeacher = roles?.teacher && userRoleIs(roles.teacher);
    const isStudent = roles?.student && userRoleIs(roles.student);

    const isAuthorTeacher = author && user && user.id === author.id;

    /* === LOAD DATA === */
    const loadData = async () => {
        try {
            const t = await getTestById(test_id);
            setTest(t);

            const c = await getCourseById(t.course_id);
            setCourse(c);

            const a = await getUserById(t.author_id);
            setAuthor(a);

            if (isStudent) {
                const att = await getStudentTestAttempts(test_id, user.id);
                setAttemptsInfo(att);

                try {
                    const res = await getStudentResults(t.course_id, t.id, user.id);
                    setStudentResult(res);
                } catch {
                    setStudentResult(null);
                }
            }

            setError(null);

        } catch {
            setError('Не удалось загрузить данные теста');
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadData();
    }, [test_id, location.key]);

    if (loading || !test) return null;

    const handleDelete = async () => {
        try {
            await deleteTest(test.course_id, test.id);
            navigate(`/teacher-page/courses/${test.course_id}`);
        } catch {
            setError('Ошибка удаления теста');
        }
    };

    /* === BACK ROUTE === */
    const backRoute = `/teacher-page/courses/${course_id}`;
    return (
        <div className="test-page">

            {/* HEADER */}
            <div className="test-header-top">

                <button
                    className="test-back-btn"
                    onClick={() => navigate(backRoute)}
                >
                    <ChevronLeft size={32} />
                </button>

                <h1 className="test-title">{test.name}</h1>

                {/* BUTTONS ONLY FOR AUTHOR (TEACHER) */}
                {(isTeacher && isAuthorTeacher) && (
                    <div className="test-header-actions">
                        <button
                            className="test-edit-btn-blue"
                            onClick={() => setShowEditPanel(true)}
                        >
                            Редактировать
                        </button>

                        <button
                            className="test-delete-btn"
                            onClick={handleDelete}
                        >
                            Удалить
                        </button>
                    </div>
                )}
            </div>

            {/* TABS */}
            <div className="test-tabs">

                {/* TAB: TEST — общая */}
                <Link
                    to={`${basePath}?tab=test`}
                    className={'admin-tab' + (activeTab === 'test' ? ' active' : '')}
                >
                    Тест
                </Link>

                <div className="admin-tab-separator">•</div>

                {/* QUESTIONS ONLY TEACHER */}
                {isTeacher && (
                    <>
                        <Link
                            to={`${basePath}?tab=questions`}
                            className={'admin-tab' + (activeTab === 'questions' ? ' active' : '')}
                        >
                            Вопросы
                        </Link>
                        <div className="admin-tab-separator">•</div>
                    </>
                )}

                {/* RESULTS — both */}
                <Link
                    to={`${basePath}?tab=results`}
                    className={'admin-tab' + (activeTab === 'results' ? ' active' : '')}
                >
                    Попытки
                </Link>
            </div>

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

            {/* === CONTENT === */}
            {activeTab === 'test' && (
                <>
                    <TestInfo test={test} author={author} course={course} />

                    {/* === STUDENT PANEL === */}
                    {user.role_id === roles?.student?.id && (
                        <StudentTestStatusPanel
                            test={test}
                            attemptsInfo={attemptsInfo}      // что ты уже загружаешь
                            result={studentResult}          // getStudentResults
                            onStart={() => navigate(`/teacher-page/courses/${course_id}/tests/${test_id}/run`)}
                        />
                    )}
                </>
            )}

            {/* QUESTIONS ONLY TEACHER */}
            {activeTab === 'questions' && isTeacher && (
                <TestQuestions
                    testId={test.id}
                    courseId={test.course_id}
                    testName={test.name}
                    canEdit={isAuthorTeacher}
                />
            )}

            {/* RESULTS — пока заглушка */}
            {activeTab === 'results' && (
                <>
                    {activeTab === "results" && (
                        isTeacher ? (
                            <TestResults
                                courseId={course_id}
                                test={test}
                            />
                        ) : (
                            <StudentAttemptsPanel
                                courseId={course_id}
                                testId={test_id}
                                studentId={user.id}
                                test={test}
                            />
                        )
                    )}

                </>
            )}


            {showEditPanel && (
                <TestEditPanel
                    test={test}
                    isEdit
                    onClose={() => setShowEditPanel(false)}
                    courseId={test.course_id}
                    onSaved={() => {
                        setShowEditPanel(false);
                        loadData();
                    }}
                />
            )}
        </div>
    );
}
