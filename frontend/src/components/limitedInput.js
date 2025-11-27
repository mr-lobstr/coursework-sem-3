// src/components/limitedInput.js
import { useState, useEffect, useRef } from "react";
import "../components-styles/limitedInput.css";

export function LimitedInput({
    value,
    onChange,
    maxLength = 50,
    placeholder,
    type = "text"
}) {
    const [count, setCount] = useState(0);

    useEffect(() => {
        setCount(value?.length || 0);
    }, [value]);

    const handleChange = (e) => {
        setCount(e.target.value.length);
        onChange(e);
    };

    return (
        <div className="li-wrapper">
            <input
                type={type}
                className="li-input"
                maxLength={maxLength}
                value={value}
                onChange={handleChange}
                placeholder={placeholder}
            />

            <div className="li-counter bottom-right">
                {count}/{maxLength}
            </div>
        </div>
    );
}


export function LimitedTextarea({
    value,
    onChange,
    maxLength,
    placeholder,
    maxHeight = 300
}) {
    const [count, setCount] = useState(0);
    const textareaRef = useRef(null);

    const hasLimit = typeof maxLength === 'number' && isFinite(maxLength) && maxLength > 0;
    
    const autoResize = () => {
        const el = textareaRef.current;
        if (!el) return;
        el.style.height = "auto";

        if (el.scrollHeight > maxHeight) {
            el.style.height = maxHeight + "px";
            el.style.overflowY = "auto";
        } else {
            el.style.height = el.scrollHeight + "px";
            el.style.overflowY = "hidden";
        }
    };

    useEffect(() => {
        setCount(value?.length || 0);
        autoResize();
    }, [value]);

    const handleChange = (e) => {
        if (hasLimit) {
            setCount(e.target.value.length);
        }

        onChange(e);
        autoResize();
    };

    return (
        <div className="li-wrapper">
            <textarea
                ref={textareaRef}
                className="li-textarea"
                maxLength={hasLimit ? maxLength : undefined}
                value={value}
                onChange={handleChange}
                placeholder={placeholder}
                rows={1}
            />

            {hasLimit && <div className="li-counter bottom-right">
                {count}/{maxLength}
            </div>}
        </div>
    );
}
